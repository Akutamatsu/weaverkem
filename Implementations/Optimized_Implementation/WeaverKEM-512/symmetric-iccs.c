/*
 * ICCS symmetric primitives (auxfunc sm3hash / pseudohash / pseudoXOF).
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "params.h"
#include "symmetric.h"
#include "auxfunc.h"

#define ICCS_XOF_MAX_BYTES 8192

void weaver_iccs_xof_absorb(xof_state *state,
                            const uint8_t seed[WEAVER_SYMBYTES],
                            uint8_t x,
                            uint8_t y)
{
  memcpy(state->msg, seed, WEAVER_SYMBYTES);
  state->msg[WEAVER_SYMBYTES] = x;
  state->msg[WEAVER_SYMBYTES + 1] = y;
  state->msg_len = WEAVER_SYMBYTES + 2;
  state->pos = 0;
}

static int iccs_xof_squeeze(uint8_t *out, size_t outlen, xof_state *state)
{
  uint8_t buf[ICCS_XOF_MAX_BYTES];
  int rc;

  if(state->pos + outlen > ICCS_XOF_MAX_BYTES)
    outlen = ICCS_XOF_MAX_BYTES - state->pos;

  rc = pseudoXOF((unsigned long long)(state->pos + outlen) * 8,
                 state->msg,
                 (unsigned long long)state->msg_len * 8,
                 buf);
  if(rc != 0) {
    memset(out, 0, outlen);
    return rc;
  }
  memcpy(out, buf + state->pos, outlen);
  state->pos += outlen;
  return 0;
}

void weaver_iccs_xof_squeezeblocks(uint8_t *out, size_t nblocks, xof_state *state)
{
  (void)iccs_xof_squeeze(out, nblocks * XOF_BLOCKBYTES, state);
}

static int iccs_xof_bytes(uint8_t *out, size_t outlen, const uint8_t *in, size_t inlen)
{
  int rc = pseudoXOF((unsigned long long)outlen * 8, in, (unsigned long long)inlen * 8, out);
  if(rc != 0) {
    memset(out, 0, outlen);
    return rc;
  }
  return 0;
}

int weaver_iccs_hash_h(uint8_t *out, const uint8_t *in, size_t inlen)
{
  int rc;
#if WEAVER_HBYTES == 32
  rc = sm3hash(256, in, (unsigned long long)inlen * 8, out);
#elif WEAVER_HBYTES == 64
  rc = pseudohash(512, in, (unsigned long long)inlen * 8, out);
#elif WEAVER_HBYTES == 128
  rc = pseudohash(1024, in, (unsigned long long)inlen * 8, out);
#else
#error "Unsupported WEAVER_HBYTES"
#endif
  if(rc != 0)
    memset(out, 0, WEAVER_HBYTES);
  return rc;
}

int weaver_iccs_hash_g(uint8_t *out, const uint8_t *in, size_t inlen)
{
  return iccs_xof_bytes(out, WEAVER_GBYTES, in, inlen);
}

int weaver_iccs_expand_keypair_seeds(uint8_t *out, const uint8_t *in, size_t inlen)
{
  return iccs_xof_bytes(out, 2 * WEAVER_SYMBYTES, in, inlen);
}

int weaver_iccs_hash_kr(uint8_t *out, size_t outlen, const uint8_t *in, size_t inlen)
{
  return iccs_xof_bytes(out, outlen, in, inlen);
}

int weaver_iccs_prf(uint8_t *out, size_t outlen, const uint8_t key[WEAVER_SYMBYTES], uint8_t nonce)
{
  uint8_t extkey[WEAVER_SYMBYTES + 1];

  memcpy(extkey, key, WEAVER_SYMBYTES);
  extkey[WEAVER_SYMBYTES] = nonce;
  return iccs_xof_bytes(out, outlen, extkey, sizeof(extkey));
}

int weaver_iccs_rkprf(uint8_t out[WEAVER_SSBYTES],
                      const uint8_t key[WEAVER_SYMBYTES],
                      const uint8_t input[WEAVER_CIPHERTEXTBYTES])
{
  uint8_t buf[WEAVER_SYMBYTES + WEAVER_CIPHERTEXTBYTES];

  memcpy(buf, key, WEAVER_SYMBYTES);
  memcpy(buf + WEAVER_SYMBYTES, input, WEAVER_CIPHERTEXTBYTES);
  return iccs_xof_bytes(out, WEAVER_SSBYTES, buf, sizeof(buf));
}

void weaver_iccs_xof_absorb_wrap(xof_state *state,
                                 const uint8_t seed[WEAVER_SYMBYTES],
                                 uint8_t x,
                                 uint8_t y)
{
  weaver_iccs_xof_absorb(state, seed, x, y);
}

void weaver_iccs_xof_squeezeblocks_wrap(uint8_t *out, size_t nblocks, xof_state *state)
{
  weaver_iccs_xof_squeezeblocks(out, nblocks, state);
}
