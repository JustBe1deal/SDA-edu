#ifndef MINHEAP_H
#define MINHEAP_H

#include <stddef.h>

/* Контейнер сохраняет собственные копии строк, включая допустимый NULL. */
struct minheap;

struct minheap *minheap_create(void);
void minheap_free(struct minheap *heap);

/* При успехе операции возвращают тот же контейнер, при ошибке — NULL;
   ошибка не освобождает и не меняет исходный контейнер. */
struct minheap *minheap_insert(struct minheap *heap, int key, char *value);
struct minheap *minheap_min(struct minheap *heap);
struct minheap *minheap_extractmin(struct minheap *heap);
struct minheap *minheap_decrease_key(struct minheap *heap, int key, int newkey);
struct minheap *minheap_delete(struct minheap *heap, int key);

/* key/value требуют непустую кучу; возвращённая строка принадлежит куче. */
int minheap_key(const struct minheap *heap);
const char *minheap_value(const struct minheap *heap);
size_t minheap_size(const struct minheap *heap);

#endif
