/**
 * \class flame::byteorder
 * \brief 	Converts unsigned integers from network to host byte order.
 *
 * Host and network byte order functions. Converts unsigned integers from network to host byte
 * order.
 *
 *  Copyright (c) 2004, SWITCH - Teleinformatikdienste fuer Lehre und Forschung
 *  All rights reserved.
 *
 *  Redistribution and use in source and binary forms, with or without
 *  modification, are permitted provided that the following conditions are met:
 *
 *   * Redistributions of source code must retain the above copyright notice,
 *     this list of conditions and the following disclaimer.
 *   * Redistributions in binary form must reproduce the above copyright notice,
 *     this list of conditions and the following disclaimer in the documentation
 *     and/or other materials provided with the distribution.
 *   * Neither the name of SWITCH nor the names of its contributors may be
 *     used to endorse or promote products derived from this software without
 *     specific prior written permission.
 */
#ifndef BYTEORDER_H_
#define BYTEORDER_H_

#include <arpa/inet.h>
#include <string.h>

/// 64-Bit network to host byte order macro
#ifdef WORDS_BIGENDIAN
#	define ntohll(n)	(n)
#else
#	define ntohll(n)	(((uint64_t)ntohl(n)) << 32) + ntohl((n) >> 32)
#endif

/// Helper type for byte order conversion
typedef struct type_mask_s {
	union {
		uint8_t val8[8];
		uint16_t val16[4];
		uint32_t val32[2];
		uint64_t val64;
	} val;
} type_mask_t;

/**
 * Reads 8 bytes from p.
 * \param p 		pointer to the buffer
 * \return uint64_t bytes read
 */
static inline uint64_t Get_val64(void *p) {
	uint8_t *in = (uint8_t *)p;
	type_mask_t mask;

	mask.val.val8[0] = in[0];
	mask.val.val8[1] = in[1];
	mask.val.val8[2] = in[2];
	mask.val.val8[3] = in[3];
	mask.val.val8[4] = in[4];
	mask.val.val8[5] = in[5];
	mask.val.val8[6] = in[6];
	mask.val.val8[7] = in[7];
	return mask.val.val64;

}

/**
 * Converts 16 bytes from host to network byte order.
 * \param in 	must be a 4 elements-array
 * \param out 	must be a pre-allocated 4-elements-array
 */
static inline void hton128(uint32_t *in, uint32_t *out) {
	type_mask_t t;

	t.val.val64 = ntohll(((uint64_t*)in)[0]);
	out[0] = t.val.val32[0];
	out[1] = t.val.val32[1];

	t.val.val64 = ntohll(((uint64_t*)in)[1]);
	out[2] = t.val.val32[0];
	out[3] = t.val.val32[1];
}

/**
 * Reads 16 bytes starting at p[0] in network byte order and returns it in out in host byte
 * order.
 * \param p 	must contain at least 16 bytes
 * \param out 	must be a pre-allocated 4-elements-array
 */
static inline void read_uint128(char *p, uint32_t *out) {
	type_mask_t t;

	t.val.val64 = ntohll(Get_val64((void *)p));
	out[0] = t.val.val32[0];
	out[1] = t.val.val32[1];

	t.val.val64 = ntohll(Get_val64((void *)(p+8)));
	out[2] = t.val.val32[0];
	out[3] = t.val.val32[1];
}

/**
 * Returns 1 byte from p.
 * \param p 	must contain at least 1 byte
 * \return uint8_t byte read
 */
static inline uint8_t read_uint8(char *p) {
	return *((uint8_t *)(p));
}

/**
 * Reads 2 bytes from p and converts it from network to host byte order.
 * \param p 		must contain at least 2 bytes
 * \return uint16_t bytes read
 */
static inline uint16_t read_uint16(char *p) {
	return ntohs(*((uint16_t *)(p)));
}

/**
 * Reads 4 bytes from p and converts it from network to host byte order.
 * \param p 		must contain at least 4 bytes
 * \return uint32_t bytes read
 */
static inline uint32_t read_uint32(char *p) {
	return ntohl(*((uint32_t *)(p)));
}

/**
 * Reads size<8 bytes from p and converts it from network to host byte order.
 * \param p 		must contain at least size bytes
 * \return uint64_t bytes read
 */
static inline uint64_t read_uint64(char *p, int size) {
	uint64_t val=0;
	memcpy(&(((char*)(&val))[8-size]),p,size);
	return ntohll(val);
}

#endif /*BYTEORDER_H_*/
