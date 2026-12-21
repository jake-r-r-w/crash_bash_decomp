/* The launcher's words (launchertext.cpp; docs/TRANSLATING.md): every one by a name, from a language's file. English is built in
 * (port/assets/lang/en.txt); another language is a file of the same lines in lang/ beside the program, made by a person translating
 * that one, and a line it hasn't got is English. Only the launcher's own: the game's words are the disc's. */
#ifndef LAUNCHERTEXT_H
#define LAUNCHERTEXT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The languages there are (English first, then lang/'s files by their names) and the game's own besides, whatever's in lang/ now: read
   again each time. A language by its code (en, fr, pt-BR...): its name for itself, who made it, and how many of English's lines it has */
int text_languages(void);
const char *text_language_code(int i);
const char *text_language_name(int i);
const char *text_language_by(int i);
int text_language_lines(int i); /* in percent of English's */
int text_language_has_file(int i);
/* The language the words are in: its code. One with no file is English */
void text_use(const char *code);
const char *text_using(void);
/* A line's words, by its name: the language's, or English's, or the name itself if neither has it (a mistake, then) */
const char *text(const char *name);
/* The same with {1} and {2} filled in, into out */
const char *text_fill(char *out, size_t size, const char *name, const char *one, const char *two);

#ifdef __cplusplus
}
#endif

#endif
