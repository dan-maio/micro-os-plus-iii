/*
 * tutor-19-capstone-4cpu -- lesson 19, the capstone, four CPUs (see ../README.md).
 *
 * The entry point only: the application is ../app/ (capstone.hpp), built for
 * four CPUs -- the build's CPU count decides the rest (app/core/config.hpp).
 */

#include "tutor.hpp"
#include "capstone.hpp"

TUTOR_LESSON ("19 capstone");

int
os_main (int, char*[])
{
  capstone::run ();
}
