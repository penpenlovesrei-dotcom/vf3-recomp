/*
 * `reader_sf.h` reclame par le lecteur @UTF repris de vgmstream.
 * SON_CRI 11.33.
 *
 * Reduit a ce que `cri_utf.c` appelle reellement -- releve sur ses sites
 * d'appel, pas suppose :
 *
 *   get_XX(buf)                        10 formes : u8 s8 u16be s16be u32be
 *                                      s32be u64be s64be f32be d64be
 *   read_XX(offset, sf)                les 10 memes
 *   read_streamfile(dst, offset, n, sf)
 *   get_streamfile_size(sf)
 *
 * Les tables @UTF sont **gros-boutiennes** : c'est pour ca qu'il n'y a que
 * des variantes `be`. Tout est lu octet par octet, donc sans supposer ni
 * l'alignement ni le boutisme de la machine.
 *
 * ATTRIBUTION -- vgmstream, licence ISC (COPYING.vgmstream, dans ce dossier) :
 * la notice de copyright et la notice de permission doivent accompagner
 * toute copie.
 */
#pragma once

#include "../streamfile.h"

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>    /* malloc / calloc / free : cri_utf.c les appelle */
#include <stdbool.h>   /* bool / true / false : idem, des la ligne 357 */

/* ---- lectures depuis un tampon -------------------------------------- */

static uint8_t  get_u8(const uint8_t* p)  { return p[0]; }
static int8_t   get_s8(const uint8_t* p)  { return (int8_t)p[0]; }

static uint16_t get_u16be(const uint8_t* p)
{
	return (uint16_t)(((uint32_t)p[0] << 8) | (uint32_t)p[1]);
}
static int16_t  get_s16be(const uint8_t* p) { return (int16_t)get_u16be(p); }

static uint32_t get_u32be(const uint8_t* p)
{
	return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16)
	     | ((uint32_t)p[2] <<  8) | ((uint32_t)p[3]);
}
static int32_t  get_s32be(const uint8_t* p) { return (int32_t)get_u32be(p); }

/* Un « id32 » est une signature de quatre caracteres ('@UTF', 'AFS2'...) lue
   comme un entier gros-boutien : meme octets, meme ordre, autre intention. */
static uint32_t get_id32be(const uint8_t* p) { return get_u32be(p); }

static uint64_t get_u64be(const uint8_t* p)
{
	return ((uint64_t)get_u32be(p) << 32) | (uint64_t)get_u32be(p + 4);
}
static int64_t  get_s64be(const uint8_t* p) { return (int64_t)get_u64be(p); }

static float get_f32be(const uint8_t* p)
{
	/* par memcpy : pas de jeu de mots sur les types, pas d'alignement
	   suppose. Le compilateur reduit ca a un MOVD. */
	const uint32_t bits = get_u32be(p);
	float f;
	memcpy(&f, &bits, sizeof(f));
	return f;
}

static double get_d64be(const uint8_t* p)
{
	const uint64_t bits = get_u64be(p);
	double d;
	memcpy(&d, &bits, sizeof(d));
	return d;
}

/* ---- lectures depuis un STREAMFILE ---------------------------------- */

static size_t read_streamfile(uint8_t* dst, offv_t offset, size_t length,
                              STREAMFILE* sf)
{
	if (sf == NULL || sf->read == NULL) { return 0; }
	return sf->read(sf, dst, offset, length);
}

static size_t get_streamfile_size(STREAMFILE* sf)
{
	if (sf == NULL || sf->get_size == NULL) { return 0; }
	return sf->get_size(sf);
}

/* Une lecture courte rend des octets nuls plutot que du hasard : le lecteur
   @UTF verifie ses tailles lui-meme, et une valeur nue vaut mieux qu'un
   tampon de pile non initialise. */
#define SF_LIRE_(n_octets, offset, sf, tampon)                                 \
	do {                                                                       \
		memset((tampon), 0, (n_octets));                                       \
		read_streamfile((tampon), (offset), (n_octets), (sf));                 \
	} while (0)

static uint8_t read_u8(offv_t o, STREAMFILE* sf)
{
	uint8_t b[1]; SF_LIRE_(1, o, sf, b); return get_u8(b);
}
static int8_t read_s8(offv_t o, STREAMFILE* sf)
{
	uint8_t b[1]; SF_LIRE_(1, o, sf, b); return get_s8(b);
}
static uint16_t read_u16be(offv_t o, STREAMFILE* sf)
{
	uint8_t b[2]; SF_LIRE_(2, o, sf, b); return get_u16be(b);
}
static int16_t read_s16be(offv_t o, STREAMFILE* sf)
{
	uint8_t b[2]; SF_LIRE_(2, o, sf, b); return get_s16be(b);
}
static uint32_t read_u32be(offv_t o, STREAMFILE* sf)
{
	uint8_t b[4]; SF_LIRE_(4, o, sf, b); return get_u32be(b);
}
static int32_t read_s32be(offv_t o, STREAMFILE* sf)
{
	uint8_t b[4]; SF_LIRE_(4, o, sf, b); return get_s32be(b);
}
static uint64_t read_u64be(offv_t o, STREAMFILE* sf)
{
	uint8_t b[8]; SF_LIRE_(8, o, sf, b); return get_u64be(b);
}
static int64_t read_s64be(offv_t o, STREAMFILE* sf)
{
	uint8_t b[8]; SF_LIRE_(8, o, sf, b); return get_s64be(b);
}
static float read_f32be(offv_t o, STREAMFILE* sf)
{
	uint8_t b[4]; SF_LIRE_(4, o, sf, b); return get_f32be(b);
}
static double read_d64be(offv_t o, STREAMFILE* sf)
{
	uint8_t b[8]; SF_LIRE_(8, o, sf, b); return get_d64be(b);
}
