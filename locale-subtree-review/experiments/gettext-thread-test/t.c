#define _GNU_SOURCE
#include <libintl.h>
#include <locale.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern int _nl_msg_cat_cntr;
static const int N = 200000;
static locale_t gKo;
static volatile int gStop;
/* A: each thread selects its language only via uselocale (no env change). */
static void* KoThread(void* p) {
  (void)p; uselocale(gKo); long bad = 0;
  for (int i = 0; i < N; ++i) if (strcmp(dgettext("demo", "HELLO"), "KO-annyeong")) ++bad;
  return (void*)bad;
}
/* C: an app-core style lookup loop: swap LANGUAGE + thread locale, look up, restore. */
static void* SwapperThread(void* p) {
  (void)p;
  while (!gStop) {
    setenv("LANGUAGE", "ko_KR.UTF-8", 1); locale_t prev = uselocale(gKo); ++_nl_msg_cat_cntr;
    (void)dgettext("demo", "HELLO");
    setenv("LANGUAGE", "en_US.UTF-8", 1); ++_nl_msg_cat_cntr; uselocale(prev);
  }
  return NULL;
}
int main(int argc, char** argv) {
  const char* dir = argv[1];
  if (!setlocale(LC_ALL, "en_US.UTF-8")) { puts("no en_US"); return 1; }
  bindtextdomain("demo", dir); bind_textdomain_codeset("demo", "UTF-8");
  gKo = newlocale(LC_MESSAGES_MASK, "ko_KR.UTF-8", duplocale(LC_GLOBAL_LOCALE));
  if (!gKo) { puts("no ko_KR"); return 1; }

  /* Case A: LANGUAGE unset; main thread (en) and a ko thread run concurrently. */
  unsetenv("LANGUAGE");
  pthread_t t; pthread_create(&t, NULL, KoThread, NULL);
  long badMain = 0; for (int i = 0; i < N; ++i) if (strcmp(dgettext("demo", "HELLO"), "EN-hello")) ++badMain;
  void* badKo; pthread_join(t, &badKo);
  printf("A (LANGUAGE unset, per-thread uselocale): main en wrong=%ld/%d, ko thread wrong=%ld/%d\n", badMain, N, (long)badKo, N);

  /* Case B: LANGUAGE set process-wide (what app-core UpdateLang does). */
  setenv("LANGUAGE", "en_US.UTF-8", 1); ++_nl_msg_cat_cntr;
  locale_t prev = uselocale(gKo);
  printf("B (LANGUAGE=en_US set, thread uselocale(ko)): thread gets \"%s\"\n", dgettext("demo", "HELLO"));
  uselocale(prev);

  /* Case C: a swapper thread does app-core style lookups while main translates in the process language. */
  gStop = 0; pthread_create(&t, NULL, SwapperThread, NULL);
  long wrong = 0; for (int i = 0; i < N; ++i) if (strcmp(dgettext("demo", "HELLO"), "EN-hello")) ++wrong;
  gStop = 1; pthread_join(t, NULL);
  printf("C (another thread swaps LANGUAGE): main expected en, wrong=%ld/%d\n", wrong, N);
  return 0;
}
