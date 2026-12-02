/*
 * Adaptateur minimal de STREAMFILE, pour le seul lecteur @UTF de vgmstream
 * (source/criutf/cri_utf.c, repris tel quel). SON_CRI 11.33.
 *
 * POURQUOI CE FICHIER EXISTE
 * --------------------------
 * `cri_utf.h` fait `#include "../streamfile.h"`, donc le lecteur cherche ce
 * nom a ce chemin. Plutot que de modifier le fichier repris -- qu'on veut
 * garder identique a l'amont, pour pouvoir le remettre a jour -- on fournit
 * l'en-tete qu'il reclame, reduit a ce que `cri_utf.c` utilise reellement.
 *
 * Et `cri_utf.c` ne touche JAMAIS un membre de la structure : il se contente
 * de transporter le pointeur et de le passer aux aides de `reader_sf.h`
 * (verifie : les seules occurrences de STREAMFILE y sont une declaration de
 * champ et un parametre). La structure n'a donc qu'a etre compatible avec
 * nos propres aides -- les six pointeurs sont ceux de l'amont, pour que la
 * disposition reste la meme si un jour on reprend davantage de vgmstream.
 *
 * ATTRIBUTION -- vgmstream, licence ISC (source/criutf/COPYING.vgmstream) :
 * la notice de copyright et la notice de permission doivent accompagner
 * TOUTE copie. Voir SON_CRI 11.33.1 pour le texte lu en entier.
 *
 * Rien de ce fichier n'est du format : c'est de la plomberie.
 */
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <string.h>

typedef int64_t offv_t;

typedef struct _STREAMFILE
{
	size_t  (*read)(struct _STREAMFILE* sf, uint8_t* dst, offv_t offset, size_t length);
	size_t  (*get_size)(struct _STREAMFILE* sf);
	offv_t  (*get_offset)(struct _STREAMFILE* sf);
	void    (*get_name)(struct _STREAMFILE* sf, char* name, size_t name_size);
	struct _STREAMFILE* (*open)(struct _STREAMFILE* sf, const char* const filename,
	                            size_t buf_size);
	void    (*close)(struct _STREAMFILE* sf);
	int     stream_index;
} STREAMFILE;

/* ------------------------------------------------------------------------
 * Un STREAMFILE servi depuis un bloc en memoire.
 *
 * C'est exactement notre cas : le module ne nous donne pas un fichier, il
 * nous donne un bloc @UTF et sa taille (SON_CRI 11.21.4, gap4 puis gap3).
 * Il n'y a donc aucun fichier a ouvrir, et `open` reste nul : le lecteur
 * @UTF ne s'en sert pas.
 * ------------------------------------------------------------------------ */
typedef struct
{
	STREAMFILE     sf;      /* doit rester en premier : on passe son adresse */
	const uint8_t* data;
	size_t         size;
} sf_memoire_t;

static size_t sf_mem_read(STREAMFILE* sf, uint8_t* dst, offv_t offset, size_t length)
{
	const sf_memoire_t* m = (const sf_memoire_t*)sf;
	if (dst == NULL || m->data == NULL || offset < 0) { return 0; }
	if ((uint64_t)offset >= (uint64_t)m->size) { return 0; }
	size_t dispo = m->size - (size_t)offset;
	if (length > dispo) { length = dispo; }       /* lecture courte, pas de debordement */
	memcpy(dst, m->data + (size_t)offset, length);
	return length;
}

static size_t sf_mem_get_size(STREAMFILE* sf)
{
	return ((const sf_memoire_t*)sf)->size;
}

static offv_t sf_mem_get_offset(STREAMFILE* sf)
{
	(void)sf;
	return 0;   /* l'amont marque ce membre « DO NOT USE » */
}

static void sf_mem_get_name(STREAMFILE* sf, char* name, size_t name_size)
{
	(void)sf;
	if (name != NULL && name_size > 0) { name[0] = '\0'; }
}

static void sf_mem_close(STREAMFILE* sf)
{
	(void)sf;   /* le bloc appartient au module : on ne libere rien */
}

static void sf_memoire_init(sf_memoire_t* m, const void* data, size_t size)
{
	memset(m, 0, sizeof(*m));
	m->data = (const uint8_t*)data;
	m->size = size;
	m->sf.read       = sf_mem_read;
	m->sf.get_size   = sf_mem_get_size;
	m->sf.get_offset = sf_mem_get_offset;
	m->sf.get_name   = sf_mem_get_name;
	m->sf.open       = NULL;
	m->sf.close      = sf_mem_close;
}
