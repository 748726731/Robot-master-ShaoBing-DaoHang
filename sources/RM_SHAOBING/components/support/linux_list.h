#ifndef _LINX_LIST_H
#define _LINX_LIST_H

typedef struct _list_t
{
  struct _list_t *next, *prev;
} list_t;

#define LIST_HEAD_INIT(name) \
  {                          \
    &(name), &(name)         \
  }

#define LIST_HEAD(name) \
  list_t name = LIST_HEAD_INIT(name)

static __inline void INIT_LIST_HEAD(list_t *list)
{
  list->next = list;
  list->prev = list;
}

static __inline void __list_add(list_t *new,
                                list_t *prev,
                                list_t *next)
{
  next->prev = new;
  new->next = next;
  new->prev = prev;
  prev->next = new;
}

static __inline void list_add(list_t *new, list_t *head)
{
  __list_add(new, head, head->next);
}

static __inline void list_add_tail(list_t *new, list_t *head)
{
  __list_add(new, head->prev, head);
}

static __inline void __list_del(list_t *prev, list_t *next)
{
  next->prev = prev;
  prev->next = next;
}

static __inline void list_del(list_t *entry)
{
  __list_del(entry->prev, entry->next);
}

static __inline void list_del_init(list_t *entry)
{
  __list_del(entry->prev, entry->next);
  INIT_LIST_HEAD(entry);
}

static __inline void list_replace(list_t *old, list_t *new)
{
  new->next = old->next;
  new->next->prev = new;
  new->prev = old->prev;
  new->prev->next = new;
}

static __inline void list_move(list_t *list, list_t *head)
{
  __list_del(list->prev, list->next);
  list_add(list, head);
}

static __inline void list_move_tail(list_t *list,
                                    list_t *head)
{
  __list_del(list->prev, list->next);
  list_add_tail(list, head);
}

static __inline int list_is_last(const list_t *list,
                                 const list_t *head)
{
  return list->next == head;
}

static __inline int list_empty(const list_t *head)
{
  return head->next == head;
}

static __inline void list_rotate_left(list_t *head)
{
  list_t *first;

  if (!list_empty(head))
  {
    first = head->next;
    list_move_tail(first, head);
  }
}

static __inline int list_is_singular(const list_t *head)
{
  return !list_empty(head) && (head->next == head->prev);
}

static __inline void __list_cut_position(list_t *list, list_t *head, list_t *entry)
{
  list_t *new_first = entry->next;
  list->next = head->next;
  list->next->prev = list;
  list->prev = entry;
  entry->next = list;
  head->next = new_first;
  new_first->prev = head;
}

static __inline void list_cut_position(list_t *list, list_t *head, list_t *entry)
{
  if (list_empty(head))
    return;
  if (list_is_singular(head) &&
      (head->next != entry && head != entry))
    return;
  if (entry == head)
    INIT_LIST_HEAD(list);
  else
    __list_cut_position(list, head, entry);
}

static __inline void __list_splice(const list_t *list, list_t *prev, list_t *next)
{
  list_t *first = list->next;
  list_t *last = list->prev;

  first->prev = prev;
  prev->next = first;

  last->next = next;
  next->prev = last;
}

static __inline void list_splice(list_t *list, list_t *head)
{
  if (!list_empty(list))
    __list_splice(list, head, head->next);
}

static __inline void list_splice_tail(list_t *list,
                                      list_t *head)
{
  if (!list_empty(list))
    __list_splice(list, head->prev, head);
}

static __inline void list_splice_init(list_t *list, list_t *head)
{
  if (!list_empty(list))
  {
    __list_splice(list, head, head->next);
    INIT_LIST_HEAD(list);
  }
}

static __inline void list_splice_tail_init(list_t *list,
                                           list_t *head)
{
  if (!list_empty(list))
  {
    __list_splice(list, head->prev, head);
    INIT_LIST_HEAD(list);
  }
}

#define list_entry(ptr, type, member) \
  ((type *)((char *)(ptr) - (unsigned long)(&((type *)0)->member)))

#define list_first_entry(ptr, type, member) \
  list_entry((ptr)->next, type, member)

#define list_last_entry(ptr, type, member) \
  list_entry((ptr)->prev, type, member)

#define list_first_entry_or_null(ptr, type, member) ({      \
  list_t *head__ = (ptr);                                   \
  list_t *pos__ = (head__->next);                           \
  pos__ != head__ ? list_entry(pos__, type, member) : NULL; \
})

#define list_for_each(pos, head) \
  for (pos = (head)->next; pos != (head); pos = pos->next)

#define list_for_each_prev(pos, head) \
  for (pos = (head)->prev; pos != (head); pos = pos->prev)

#define list_for_each_safe(pos, n, head)  \
  for (pos = (head)->next, n = pos->next; \
       pos != (head);                     \
       pos = n, n = pos->next)

#define list_for_each_prev_safe(pos, n, head) \
  for (pos = (head)->prev, n = pos->prev;     \
       pos != (head);                         \
       pos = n, n = pos->prev)

#endif
