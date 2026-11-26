#ifndef FIBHEAP_H
#define FIBHEAP_H

/* Куча представлена указателем на её минимум; пустая куча — NULL.
   Узлы владеют копиями строк, включая допустимый NULL. */
struct fibheap;

/* В случае ошибки выделения памяти возвращает NULL; прежняя куча сохранена.
   out получает стабильный адрес нового узла или NULL при ошибке. */
struct fibheap *fibheap_insert(struct fibheap *heap, int key, char *value);
struct fibheap *fibheap_insert_with_node(struct fibheap *heap, int key, char *value,
                                         struct fibheap **out);
struct fibheap *fibheap_min(struct fibheap *heap);

/* Только независимые кучи или NULL; после объединения прежние указатели
   на минимумы нельзя использовать как отдельные кучи. */
struct fibheap *fibheap_union(struct fibheap *heap1, struct fibheap *heap2);
struct fibheap *fibheap_extractmin(struct fibheap *heap);

/* node должен принадлежать heap и оставаться действительным. При увеличении
   ключа или node == NULL возвращается прежний минимум. */
struct fibheap *fibheap_decrease_key(struct fibheap *heap, struct fibheap *node,
                                     int newkey);
/* Если ключа нет, возвращается прежний минимум. */
struct fibheap *fibheap_delete(struct fibheap *heap, int key);

/* key/value требуют ненулевой узел; возвращённая строка принадлежит куче. */
int fibheap_key(const struct fibheap *node);
const char *fibheap_value(const struct fibheap *node);
void fibheap_free(struct fibheap *heap);

#endif
