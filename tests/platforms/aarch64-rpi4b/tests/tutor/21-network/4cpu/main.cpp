/*
 * tutor-21-network-4cpu -- lesson 21, four CPUs (see ../README.md).
 *
 * The entry point only: the lesson is ../app/network.cpp, built for
 * four CPUs -- the build's CPU count decides the rest.
 */

#include "tutor.hpp"
#include "network.hpp"

TUTOR_LESSON ("21 network");

int
os_main (int, char*[])
{
  lesson21::run ();
}
