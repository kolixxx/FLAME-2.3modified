/**
 * \class flame::lookup3.h
 * \brief 	Hash functions.
 *
 * Hash functions.
 *
 * Copyright (c) 2006, Arno Wagner.
 * Derived from lookup3.c by Bob Jenkins, May 2006, Public Domain.
 *
 * \author Arno Wagner (arno@wagner.name)
 * \author Bernhard Tellenbach (bernhard.tellenbach@airmail.ch) [Some changes and modifications]
 *
 * Distributed under the Gnu Public License version 2 or the modified
 * BSD license (see file COPYING)
 */

#include <stdint.h>
#include <cstring>

 uint32_t hashlittle( const void *key, size_t length, uint32_t initval);
 void hashlittle2(
  const void *key,       /* the key to hash */
  size_t      length,    /* length of the key */
  uint32_t   *pc,        /* IN: primary initval, OUT: primary hash */
  uint32_t   *pb);        /* IN: secondary initval, OUT: secondary hash */


