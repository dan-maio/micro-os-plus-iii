/*
 * tutor-21-network-1cpu -- lesson 21, one CPU (see ../README.md).
 *
 * The entry point only: the lesson is ../app/network.cpp, built for
 * one CPU -- the build's CPU count decides the rest.
 */

#include "tutor.hpp"
#include "network.hpp"

TUTOR_LESSON ("21 network");

int
os_main (int, char*[])
{
  lesson21::run ();
}
