/*
 * `log.h` reclame par le lecteur @UTF repris de vgmstream. SON_CRI 11.33.
 *
 * `cri_utf.c` n'appelle qu'une seule macro, `VGM_LOG`, et une seule fois de
 * facon active (ligne 217 : « odd=@UTF: name + default + row column found ») ;
 * les deux autres occurrences sont commentees a l'amont. On la neutralise :
 * notre journal est celui de l'hote (`note()` dans CriAtomHost.cpp), et
 * melanger les deux rendrait les relevés illisibles.
 *
 * Macro variadique : l'appel de la ligne 217 passe plus d'arguments que son
 * format n'a de specificateurs (bogue benin de l'amont). En la neutralisant
 * on evite aussi ca -- mais on ne touche pas au fichier repris.
 *
 * Si un jour il faut voir ces messages, remplacer par un fprintf : c'est le
 * seul endroit a changer.
 */
#pragma once

#define VGM_LOG(...)             ((void)0)
#define vgm_logi(...)            ((void)0)   /* appele ligne 129 */
#define vgm_logd(...)            ((void)0)
#define VGM_LOG_ONCE(...)        ((void)0)
#define VGM_ASSERT(cond, ...)    ((void)0)
#define VGM_ASSERT_ONCE(c, ...)  ((void)0)
