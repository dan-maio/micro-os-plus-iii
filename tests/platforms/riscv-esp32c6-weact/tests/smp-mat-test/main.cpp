/*
 * WeAct ESP32-C6-A copy of riscv-milkv-duo/tests/smp-mat-test, changed for
 * the C6's memory (512 KiB SRAM, no PSRAM; 8 MiB flash):
 *   - N 300 -> 250, B 50 -> 25;
 *   - the input matrix A is computed at build time (the same generator:
 *     newlib's rand() LCG, seed 42) and placed in flash (.flash.rodata,
 *     linker-flash.ld; OpenOCD writes it at 0x400000, the test maps it at
 *     0x42400000 and reads it through the cache);
 *   - one N x N work matrix in SRAM: the block solver's A_block, then the
 *     classical solver's LU (it starts after the block result is complete);
 *   - the 441 KiB SRAM window (linker-flash.ld).
 * Measured sizes (N = 100 build): everything but the matrices ~142 KiB; with
 * the work matrix (N = 250: 244 KiB) the window keeps ~30 KiB of margin. N =
 * 300 (352 KiB) does not fit, even with A in flash.
 * The Cortex-M Pico 2 test smp-mat-test (micro-os-plus-iii-cortexm,
 * test/pico2/smp-mat-test), through its RISC-V Pico 2 port, on the Milk-V
 * Duo's C906 hart: one hart (OS_NCPU = 1, the core-1 launch compiled out),
 * the RP2350 TIMER0 replaced by rdtime (25 MHz on the Duo), the barrier's SIO
 * hardware spinlock by an AMO spinlock, and the RP2350B size (N = 300,
 * B = 50) so the C906's hardware FPU compares with Hazard3's software float.
 */
/*
 * smp-mat-test (Pico 2 / RP2350) — parallel block linear equation solver,
 * the pico2 port of the A7 `smp_test4` (N = 100, B = 50, 2 cores).
 *
 * Solves A x = b (N x N, diagonally dominant) three ways:
 *   1. a Thread-Pool demo (10 workers, 20 tasks) proving cross-core task
 *      distribution through a semaphore+mutex pool;
 *   2. a PARALLEL BLOCK elimination (the real test): block Gaussian
 *      elimination with block size B, row blocks distributed across the two
 *      cores, synchronized by generation-based spin BARRIERS, with core 0
 *      doing the diagonal LU + back substitution;
 *   3. a CLASSICAL N x N LU solve on core 0, as ground truth.
 * Then it compares the two solutions (max/sum absolute difference), times
 * both, and prints the speedup.
 *
 * pico2 adaptations vs the A7 original:
 *   - the A7's Barrier used __sync_lock_test_and_set (LDREX/STREX), which is
 *     ONLY per-core exclusive on the dual-core RP2350 -> replaced with the SIO
 *     hardware spinlock (slots 2/3; 0 = kernel, 1 = console);
 *   - the ARM Physical Counter (CNTPCT) -> RP2350 TIMER0 microsecond counter;
 *   - core 1 is launched by the bootrom FIFO (multicore::launch_core1) instead
 *     of the A7's smp::start_secondary_cores;
 *   - UART/LED via the pico2 BSP (snprintf helpers; no float printf in the
 *     nano library).
 *
 * Output on UART0 @115200; the LED blinks while the solver runs and becomes a
 * heartbeat after the summary.
 */

#include <cmsis-plus/rtos/os.h>

#include <flash.hpp>
#include <led.hpp>
#include <clint.hpp>
#include <riscv-board.hpp>
#include <riscv-csr.hpp>
#include <uart.hpp>
#include <hw_result.hpp>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

using namespace os::rtos;

#if !defined(OS_NCPU)
#define OS_NCPU 1
#endif

#if OS_NCPU > 1
#error "the Duo runs the kernel on one hart"
#endif

// ----------------------------------------------------------------------------
// Time: rdtime (riscv_board::TIMEBASE_HZ), in microseconds.
// ----------------------------------------------------------------------------
namespace
{
  void
  timer_init (void)
  {
  }

  inline std::uint32_t
  timer_us32 (void)
  {
    return static_cast<std::uint32_t> (clint::now ()
                                       / (riscv_board::TIMEBASE_HZ / 1000000u));
  }

  // ---- Console helpers (snprintf; the nano lib has no float printf) --------
  void
  write_str (const char* s)
  {
    uart::write (s);
  }

  void
  led_toggle (void)
  {
    static bool on = false;
    on = !on;
    if (on)
      {
        led::on ();
      }
    else
      {
        led::off ();
      }
  }

  void
  write_fmt (const char* fmt, ...)
  {
    char b[96];
    std::va_list args;
    va_start (args, fmt);
    int n = std::vsnprintf (b, sizeof (b), fmt, args);
    va_end (args);
    if (n < 0)
      {
        n = 0;
      }
    if (n > static_cast<int> (sizeof (b)) - 1)
      {
        n = static_cast<int> (sizeof (b)) - 1;
      }
    uart::write (b, static_cast<std::size_t> (n));
  }

  void
  print_float (float val)
  {
    char b[32];
    if (val < 0.0f)
      {
        uart::write ("-");
        val = -val;
      }
    int int_part = static_cast<int> (val);
    int frac_part
        = static_cast<int> ((val - int_part) * 1000000.0f + 0.5f);
    if (frac_part >= 1000000)
      {
        int_part = int_part + 1;
        frac_part = frac_part - 1000000;
      }
    int n = std::snprintf (b, sizeof (b), "%d.%06d", int_part, frac_part);
    uart::write (b, static_cast<std::size_t> (n));
  }

  void
  print_time_us (double time_us)
  {
    char b[32];
    int int_part = static_cast<int> (time_us);
    int frac_part
        = static_cast<int> ((time_us - int_part) * 1000.0 + 0.5);
    if (frac_part >= 1000)
      {
        int_part = int_part + 1;
        frac_part = frac_part - 1000;
      }
    int n = std::snprintf (b, sizeof (b), "%d.%03d us", int_part, frac_part);
    uart::write (b, static_cast<std::size_t> (n));
  }

  void
  print_ratio (double ratio)
  {
    char b[32];
    int int_part = static_cast<int> (ratio);
    int frac_part
        = static_cast<int> ((ratio - int_part) * 1000.0 + 0.5);
    if (frac_part >= 1000)
      {
        int_part = int_part + 1;
        frac_part = frac_part - 1000;
      }
    int n = std::snprintf (b, sizeof (b), "%d.%03d", int_part, frac_part);
    uart::write (b, static_cast<std::size_t> (n));
  }
}

// ----------------------------------------------------------------------------
// Solver dimensions
// ----------------------------------------------------------------------------
// WeAct ESP32-C6-A: N = 250, A in flash, one work matrix in SRAM (see the
// top of the file). B = 25: at 50 the ten B x B workspaces need 100 KB.
#define N 250
#define B 25

// ----------------------------------------------------------------------------
// Generation-based spin barrier, protected by an AMO spinlock.
// ----------------------------------------------------------------------------
class Barrier
{
public:
  void
  init (int count, std::uint32_t sio_slot)
  {
    target_count = count;
    current_count = 0;
    generation = 0;
    slot_ = sio_slot;
  }

  void
  wait (void)
  {
    __asm__ volatile ("fence rw, rw" ::: "memory");
    int gen = generation;

    // Take the barrier's spinlock: an AMO (amoswap.aq). The RP2350 version
    // used an SIO hardware spinlock (its LDREX/STREX were per-core only).
    while (__atomic_exchange_n (&lock_, 1u, __ATOMIC_ACQUIRE) != 0u)
      {
        this_thread::yield ();
      }

    current_count = current_count + 1;
    if (current_count == target_count)
      {
        current_count = 0;
        generation = generation + 1;
        __atomic_store_n (&lock_, 0u, __ATOMIC_RELEASE); // release
      }
    else
      {
        __atomic_store_n (&lock_, 0u, __ATOMIC_RELEASE); // release
        while (generation == gen)
          {
            this_thread::yield ();
          }
      }

    __asm__ volatile ("fence rw, rw" ::: "memory");
  }

private:
  int target_count;
  volatile int current_count;
  volatile int generation;
  std::uint32_t slot_;
  std::uint32_t lock_ = 0; // AMO spinlock (the RP2350 used an SIO one)
};

// ----------------------------------------------------------------------------
// Thread Pool (10 workers, cross-core tasks)
// ----------------------------------------------------------------------------
typedef void (*task_t) (void* arg);

struct Task
{
  task_t func;
  void* arg;
};

#define POOL_SIZE 10
#define TASK_QUEUE_SIZE 32

class ThreadPool
{
public:
  ThreadPool ()
      : sem_tasks_ ("pool_tasks", TASK_QUEUE_SIZE, 0),
        sem_free_ ("pool_free", TASK_QUEUE_SIZE, TASK_QUEUE_SIZE)
  {
    head_ = 0;
    tail_ = 0;
    count_ = 0;
  }

  void start ();
  bool submit (task_t func, void* arg);
  void worker_loop ();

private:
  Task queue_[TASK_QUEUE_SIZE];
  int head_;
  int tail_;
  int count_;

  mutex mutex_;
  semaphore_counting sem_tasks_;
  semaphore_counting sem_free_;
};

static ThreadPool g_pool;
static char pool_thread_names[POOL_SIZE][16];
alignas (thread::stack::allocation_element_t) static thread::stack::element_t
    pool_stacks[POOL_SIZE][512];
static thread* pool_threads[POOL_SIZE];

static void*
pool_worker_func (void* arg)
{
  ThreadPool* pool = static_cast<ThreadPool*> (arg);
  pool->worker_loop ();
  return nullptr;
}

void
ThreadPool::start ()
{
  for (int i = 0; i < POOL_SIZE; ++i)
    {
      thread::attributes attr = thread::initializer;
      attr.th_stack_address = pool_stacks[i];
      attr.th_stack_size_bytes = sizeof (pool_stacks[i]);

      std::snprintf (pool_thread_names[i], 16, "pool_%02d", i);

      pool_threads[i]
          = new thread (pool_thread_names[i], pool_worker_func, this, attr);
      // One hart: no affinity to set (the SMP scheduler's cpu_affinity()).
    }
}

bool
ThreadPool::submit (task_t func, void* arg)
{
  sem_free_.wait ();

  mutex_.lock ();
  queue_[tail_].func = func;
  queue_[tail_].arg = arg;
  tail_ = (tail_ + 1) % TASK_QUEUE_SIZE;
  count_ = count_ + 1;
  mutex_.unlock ();

  sem_tasks_.post ();
  return true;
}

void
ThreadPool::worker_loop ()
{
  while (true)
    {
      sem_tasks_.wait ();

      mutex_.lock ();
      Task task = queue_[head_];
      head_ = (head_ + 1) % TASK_QUEUE_SIZE;
      count_ = count_ - 1;
      mutex_.unlock ();

      sem_free_.post ();

      if (task.func)
        {
          task.func (task.arg);
        }
    }
}

static volatile int g_pool_task_count = 0;
static mutex g_pool_print_mutex;

static void
pool_demo_task (void* arg)
{
  int id = static_cast<int> (reinterpret_cast<std::intptr_t> (arg));
  volatile int sum = 0;
  for (int i = 0; i < 10000; ++i)
    {
      sum = sum + i;
    }
  g_pool_print_mutex.lock ();
  write_fmt ("Thread Pool: Worker executed task %d on CPU %u\n", id,
             0u /* one hart */);
  g_pool_task_count = g_pool_task_count + 1;
  g_pool_print_mutex.unlock ();
}

// ----------------------------------------------------------------------------
// Solver globals
// ----------------------------------------------------------------------------
static Barrier g_barrier_lu;
static Barrier g_barrier_step;
static volatile bool g_solver_done = false;
static volatile std::uint32_t g_block_start_us = 0;
static volatile std::uint32_t g_block_end_us = 0;

// ---- The input matrix, built at compile time, in flash ----------------------
// The generator of the original (srand (42); A[i][j] = -5 + rand () /
// (RAND_MAX / 10); then the diagonal = the row's off-diagonal |sum| + 5),
// with newlib's rand(): next = next * 6364136223846793005 + 1, result
// (next >> 32) & RAND_MAX, RAND_MAX 0x7FFFFFFF.
struct matrix_nn
{
  float m[N][N];
};

static constexpr matrix_nn
make_input_matrix (void)
{
  matrix_nn a{};
  std::uint64_t next = 42u;
  constexpr float rand_max = 2147483647.0f;
  for (int i = 0; i < N; ++i)
    {
      for (int j = 0; j < N; ++j)
        {
          next = next * 6364136223846793005ull + 1u;
          const auto r = static_cast<std::int32_t> ((next >> 32) & 0x7FFFFFFFu);
          a.m[i][j] = -5.0f + static_cast<float> (r) / (rand_max / 10.0f);
        }
    }
  for (int i = 0; i < N; ++i)
    {
      float sum = 0.0f;
      for (int j = 0; j < N; ++j)
        {
          if (i != j)
            {
              sum = sum + (a.m[i][j] < 0.0f ? -a.m[i][j] : a.m[i][j]);
            }
        }
      a.m[i][i] = sum + 5.0f; // strictly diagonally dominant
    }
  return a;
}

__attribute__ ((section (".flash.rodata"), used))
constinit const matrix_nn input_matrix = make_input_matrix ();
static const float (&A)[N][N] = input_matrix.m;

extern "C" char __flash_start[]; // linker-flash.ld
extern "C" char __flash_end[];

static float b[N];

// The one N x N work matrix: the block solver's A_block, then the classical
// solver's LU (solve_classical(), after the block result is complete).
static float A_block[N][N];
static float b_block[N];
static float x_block[N];

static float x_classic[N];

static float LU_k_T[B][B];
static int pivot_k_T[B];

alignas (thread::stack::allocation_element_t) static thread::stack::element_t
    solver_stacks[OS_NCPU][1024];
static thread* solver_threads[OS_NCPU];
static char solver_thread_names[OS_NCPU][16];

// ----------------------------------------------------------------------------
// LU utilities for B x B blocks
// ----------------------------------------------------------------------------
static bool
lu_decompose (const float M[B][B], float LU[B][B], int pivot[B])
{
  for (int i = 0; i < B; ++i)
    {
      for (int j = 0; j < B; ++j)
        {
          LU[i][j] = M[i][j];
        }
      pivot[i] = i;
    }
  for (int i = 0; i < B; ++i)
    {
      float max_val = 0.0f;
      int max_row = i;
      for (int r = i; r < B; ++r)
        {
          float val = std::abs (LU[r][i]);
          if (val > max_val)
            {
              max_val = val;
              max_row = r;
            }
        }
      if (max_val < 1e-9f)
        {
          return false; // Singular
        }
      if (max_row != i)
        {
          std::swap (pivot[i], pivot[max_row]);
          for (int c = 0; c < B; ++c)
            {
              std::swap (LU[i][c], LU[max_row][c]);
            }
        }
      for (int r = i + 1; r < B; ++r)
        {
          float factor = LU[r][i] / LU[i][i];
          LU[r][i] = factor;
          for (int c = i + 1; c < B; ++c)
            {
              LU[r][c] = LU[r][c] - factor * LU[i][c];
            }
        }
    }
  return true;
}

static void
lu_solve (const float LU[B][B], const int pivot[B], const float Y[B],
          float X[B])
{
  float temp[B];
  for (int i = 0; i < B; ++i)
    {
      temp[i] = Y[pivot[i]];
      for (int j = 0; j < i; ++j)
        {
          temp[i] = temp[i] - LU[i][j] * temp[j];
        }
    }
  for (int i = B - 1; i >= 0; --i)
    {
      X[i] = temp[i];
      for (int j = i + 1; j < B; ++j)
        {
          X[i] = X[i] - LU[i][j] * X[j];
        }
      X[i] = X[i] / LU[i][i];
    }
}

// Solve A_T * M_T = Src_T and transpose the result back to Dest.
static void
solve_block_transpose (const float LU_T[B][B], const int pivot_T[B],
                       const float Src[B][B], float Dest[B][B],
                       float Src_T[B][B], float M_T[B][B])
{
  for (int i = 0; i < B; ++i)
    {
      for (int j = 0; j < B; ++j)
        {
          Src_T[i][j] = Src[j][i];
        }
    }
  for (int col = 0; col < B; ++col)
    {
      float y[B];
      float x[B];
      for (int r = 0; r < B; ++r)
        {
          y[r] = Src_T[r][col];
        }
      lu_solve (LU_T, pivot_T, y, x);
      for (int r = 0; r < B; ++r)
        {
          M_T[r][col] = x[r];
        }
    }
  for (int i = 0; i < B; ++i)
    {
      for (int j = 0; j < B; ++j)
        {
          Dest[i][j] = M_T[j][i];
        }
    }
}

static void
mat_mul_sub (const float M[B][B], const float X[B][B], float Dest[B][B])
{
  for (int i = 0; i < B; ++i)
    {
      for (int j = 0; j < B; ++j)
        {
          float sum = 0.0f;
          for (int k = 0; k < B; ++k)
            {
              sum = sum + M[i][k] * X[k][j];
            }
          Dest[i][j] = Dest[i][j] - sum;
        }
    }
}

static void
vec_mul_sub (const float M[B][B], const float v[B], float Dest[B])
{
  for (int i = 0; i < B; ++i)
    {
      float sum = 0.0f;
      for (int k = 0; k < B; ++k)
        {
          sum = sum + M[i][k] * v[k];
        }
      Dest[i] = Dest[i] - sum;
    }
}

static void
get_matrix_block (const float Src[N][N], int br, int bc, float Dest[B][B])
{
  for (int i = 0; i < B; ++i)
    {
      for (int j = 0; j < B; ++j)
        {
          Dest[i][j] = Src[br * B + i][bc * B + j];
        }
    }
}

static void
set_matrix_block (float Dest[N][N], int br, int bc, const float Src[B][B])
{
  for (int i = 0; i < B; ++i)
    {
      for (int j = 0; j < B; ++j)
        {
          Dest[br * B + i][bc * B + j] = Src[i][j];
        }
    }
}

// ----------------------------------------------------------------------------
// Per-core solver worker (block parallel elimination)
// ----------------------------------------------------------------------------
static void*
solver_thread_func (void* arg)
{
  int core_id = static_cast<int> (reinterpret_cast<std::intptr_t> (arg));
  int num_blocks = N / B;

  // Per-core workspace (static to keep thread stacks tiny). A_kj doubles as
  // the A_ik scratch: it is only needed again after solve_block_transpose.
  static float workspace_Src_T[OS_NCPU][B][B];
  static float workspace_M_T[OS_NCPU][B][B];
  static float M_local[OS_NCPU][B][B];
  static float A_kj[OS_NCPU][B][B];
  static float A_ij[OS_NCPU][B][B];

  if (core_id == 0)
    {
      g_block_start_us = timer_us32 ();
    }

  for (int k = 0; k < num_blocks - 1; ++k)
    {
      if (core_id == 0)
        {
          // Core 0: LU-decompose the diagonal block A_kk (transposed layout).
          static float A_kk_T[B][B];
          for (int i = 0; i < B; ++i)
            {
              for (int j = 0; j < B; ++j)
                {
                  A_kk_T[i][j] = A_block[k * B + j][k * B + i];
                }
            }
          lu_decompose (A_kk_T, LU_k_T, pivot_k_T);
        }

      g_barrier_lu.wait ();

      // All cores: compute multipliers + update their assigned row blocks.
      for (int i = k + 1; i < num_blocks; ++i)
        {
          if ((i - (k + 1)) % OS_NCPU == core_id)
            {
              // A_ik = A_block[i][k]
              get_matrix_block (A_block, i, k, A_kj[core_id]);
              solve_block_transpose (
                  LU_k_T, pivot_k_T, A_kj[core_id], M_local[core_id],
                  workspace_Src_T[core_id], workspace_M_T[core_id]);

              // A_ij = A_ij - M_ik * A_kj  for j > k
              for (int j = k + 1; j < num_blocks; ++j)
                {
                  get_matrix_block (A_block, k, j, A_kj[core_id]);
                  get_matrix_block (A_block, i, j, A_ij[core_id]);
                  mat_mul_sub (M_local[core_id], A_kj[core_id],
                               A_ij[core_id]);
                  set_matrix_block (A_block, i, j, A_ij[core_id]);
                }

              // b_i = b_i - M_ik * b_k
              vec_mul_sub (M_local[core_id], &b_block[k * B],
                           &b_block[i * B]);
            }
        }

      g_barrier_step.wait ();
    }

  // Final block k = num_blocks - 1: sequential back substitution (core 0).
  if (core_id == 0)
    {
      static float A_ii[B][B];
      static float LU_ii[B][B];
      static float A_ij_temp[B][B];
      static int pivot_ii[B];
      static float temp_bi[B];

      for (int i = num_blocks - 1; i >= 0; --i)
        {
          for (int r = 0; r < B; ++r)
            {
              temp_bi[r] = b_block[i * B + r];
            }
          for (int j = i + 1; j < num_blocks; ++j)
            {
              get_matrix_block (A_block, i, j, A_ij_temp);
              for (int r = 0; r < B; ++r)
                {
                  for (int c = 0; c < B; ++c)
                    {
                      temp_bi[r] = temp_bi[r]
                                   - A_ij_temp[r][c] * x_block[j * B + c];
                    }
                }
            }
          get_matrix_block (A_block, i, i, A_ii);
          lu_decompose (A_ii, LU_ii, pivot_ii);
          lu_solve (LU_ii, pivot_ii, temp_bi, &x_block[i * B]);
        }

      g_block_end_us = timer_us32 ();
      g_solver_done = true;
    }

  g_barrier_lu.wait (); // sync all cores at exit

  for (;;)
    {
      sysclock.sleep_for (10000);
    }
  return nullptr;
}

// ----------------------------------------------------------------------------
// Classical N x N LU solve (ground truth, core 0)
// ----------------------------------------------------------------------------
static bool
solve_classical (const float src_A[N][N], const float src_b[N],
                 float dest_x[N])
{
  // A_block's memory: the block solver has finished with it (its result is
  // in x_block), and SRAM holds only one N x N matrix besides A in flash.
  float (&LU)[N][N] = A_block;
  static int pivot[N];
  float temp[N];

  for (int i = 0; i < N; ++i)
    {
      for (int j = 0; j < N; ++j)
        {
          LU[i][j] = src_A[i][j];
        }
      pivot[i] = i;
    }

  for (int i = 0; i < N; ++i)
    {
      float max_val = 0.0f;
      int max_row = i;
      for (int r = i; r < N; ++r)
        {
          float val = std::abs (LU[r][i]);
          if (val > max_val)
            {
              max_val = val;
              max_row = r;
            }
        }
      if (max_val < 1e-9f)
        {
          return false; // Singular
        }
      if (max_row != i)
        {
          std::swap (pivot[i], pivot[max_row]);
          for (int c = 0; c < N; ++c)
            {
              std::swap (LU[i][c], LU[max_row][c]);
            }
        }
      for (int r = i + 1; r < N; ++r)
        {
          float factor = LU[r][i] / LU[i][i];
          LU[r][i] = factor;
          for (int c = i + 1; c < N; ++c)
            {
              LU[r][c] = LU[r][c] - factor * LU[i][c];
            }
        }
    }

  // Forward substitution (L * temp = b_pivoted).
  for (int i = 0; i < N; ++i)
    {
      temp[i] = src_b[pivot[i]];
      for (int j = 0; j < i; ++j)
        {
          temp[i] = temp[i] - LU[i][j] * temp[j];
        }
    }

  // Backward substitution (U * x = temp).
  for (int i = N - 1; i >= 0; --i)
    {
      dest_x[i] = temp[i];
      for (int j = i + 1; j < N; ++j)
        {
          dest_x[i] = dest_x[i] - LU[i][j] * dest_x[j];
        }
      dest_x[i] = dest_x[i] / LU[i][i];
    }

  return true;
}

// ----------------------------------------------------------------------------
// Main
// ----------------------------------------------------------------------------
int
os_main (int /*argc*/, char* /*argv*/[])
{
  using namespace os::rtos;


  led::init ();
  timer_init ();

  g_barrier_lu.init (OS_NCPU, 2);   // (the slot numbers are the RP2350's)
  g_barrier_step.init (OS_NCPU, 3);
  g_solver_done = false;

  write_str ("\n");
  write_str ("=============================================\n");
  write_str ("  " PORT_BANNER_LONG " - micro-os-plus-iii\n");
  write_str ("  smp-mat-test : parallel block linear solver\n");
  write_fmt ("  N = %d, B = %d, cores = %d\n", N, B, OS_NCPU);
  write_str ("=============================================\n");

  // One hart: no core 1 to launch (the Pico 2 version registers idle1 and
  // launches core 1 here).

  // ---- Thread Pool demo ----------------------------------------------------
  write_str ("Starting Thread Pool of 10 worker threads...\n");
  g_pool.start ();

  write_str ("Submitting 20 tasks to the Thread Pool...\n");
  for (int i = 0; i < 20; ++i)
    {
      g_pool.submit (pool_demo_task, reinterpret_cast<void*> (i));
    }

  while (g_pool_task_count < 20)
    {
      sysclock.sleep_for (10);
    }
  write_str ("Thread Pool demo finished. All 20 tasks executed successfully.\n\n");

  // ---- Validate blocks / generate the diagonally dominant system -----------
  if (N % B != 0)
    {
      write_fmt ("ERROR: N (%d) must be divisible by B (%d)!\n", N, B);
      hw_result::fail (); // a configuration error ends the run (no wfi park)
      for (;;)
        {
        }
    }
  int num_blocks = N / B;
  if (num_blocks % OS_NCPU != 0)
    {
      write_fmt ("ERROR: number of blocks N/B (%d) must be a multiple of %d!\n",
                 num_blocks, OS_NCPU);
      hw_result::fail (); // a configuration error ends the run (no wfi park)
      for (;;)
        {
        }
    }

  // The input matrix: built at compile time, written to flash by OpenOCD;
  // mapped here before the first read.
  flash::map (__flash_start, __flash_end);
  write_fmt ("Diagonally dominant %d x %d matrix in flash at 0x%08x "
             "(%u KiB, built at compile time)\n",
             N, N, static_cast<unsigned> (reinterpret_cast<std::uintptr_t> (A)),
             static_cast<unsigned> (sizeof (input_matrix) / 1024u));
  for (int i = 0; i < N; ++i)
    {
      b[i] = 1.0f;
    }

  for (int i = 0; i < N; ++i)
    {
      for (int j = 0; j < N; ++j)
        {
          A_block[i][j] = A[i][j];
        }
      b_block[i] = b[i];
    }

  // ---- Launch the parallel solver threads ----------------------------------
  write_str ("Starting parallel 2-core block elimination...\n");
  for (int c = 0; c < OS_NCPU; ++c)
    {
      thread::attributes attr = thread::initializer;
      attr.th_stack_address = solver_stacks[c];
      attr.th_stack_size_bytes = sizeof (solver_stacks[c]);

      std::snprintf (solver_thread_names[c], 16, "solver_c%d", c);

      solver_threads[c]
          = new thread (solver_thread_names[c], solver_thread_func,
                        reinterpret_cast<void*> (static_cast<std::intptr_t> (c)), attr);
    }

  bool led_state = false;
  while (!g_solver_done)
    {
      sysclock.sleep_for (100);
      led_state = !led_state;
      if (led_state)
        {
          led::on ();
        }
      else
        {
          led::off ();
        }
    }
  led::off ();
  write_str ("Block elimination finished.\n");

  // ---- Classical solve (ground truth) --------------------------------------
  write_str ("Solving full system using classical elimination...\n");
  std::uint32_t classic_start = timer_us32 ();
  solve_classical (A, b, x_classic);
  std::uint32_t classic_end = timer_us32 ();
  write_str ("Classical elimination finished.\n\n");

  // ---- Performance + comparison --------------------------------------------
  std::uint32_t block_us = g_block_end_us - g_block_start_us;
  std::uint32_t classic_us = classic_end - classic_start;

  write_str ("+---------------------------------------------------+\n");
  write_str ("| COMPARING BLOCK ELIMINATION VS CLASSICAL SOLVER  |\n");
  write_str ("+---------------------------------------------------+\n");
  float max_diff = 0.0f;
  float sum_diff = 0.0f;
  for (int i = 0; i < N; ++i)
    {
      float diff = std::abs (x_block[i] - x_classic[i]);
      sum_diff = sum_diff + diff;
      if (diff > max_diff)
        {
          max_diff = diff;
        }
      // Every element is compared; every tenth is printed (x[0], x[10], ...)
      // -- each line costs semihosting round trips on the board.
      if ((i % 10) != 0)
        {
          continue;
        }
      write_str ("x[");
      write_fmt ("%d", i);
      write_str ("] Block = ");
      print_float (x_block[i]);
      write_str (" | Classic = ");
      print_float (x_classic[i]);
      write_str (" | Abs Diff = ");
      print_float (diff);
      write_str ("\n");
    }
  write_str ("-----------------------------------------------------\n");
  write_str ("Total Absolute Difference (Sum): ");
  print_float (sum_diff);
  write_str ("\n");
  write_str ("Max Absolute Difference:        ");
  print_float (max_diff);
  write_str ("\n");
  write_str ("-----------------------------------------------------\n");
  write_str ("Performance Metrics:\n");
  write_str ("  Parallel Block Solver: ");
  print_time_us (static_cast<double> (block_us));
  write_str ("\n");
  write_str ("  Classical Solver:      ");
  print_time_us (static_cast<double> (classic_us));
  write_str ("\n");
  write_str ("  Speedup Ratio:         ");
  print_ratio (classic_us > 0
                   ? static_cast<double> (classic_us)
                         / static_cast<double> (block_us)
                   : 0.0);
  write_str ("x\n");
  write_str ("+---------------------------------------------------+\n");

  bool pass = (max_diff < 0.01f);
  write_fmt ("RESULT: %s\n",
             pass ? "PASS (block == classical within tolerance)"
                  : "FAIL");
  write_str ("---------------------------------------------\n");

  // End the run with the verdict (semihosting exit).
  if (pass)
    {
      hw_result::ok ();
    }
  else
    {
      hw_result::fail ();
    }

  for (;;)
    {
      sysclock.sleep_for (200);
      led_toggle ();
    }
  return 0;
}
