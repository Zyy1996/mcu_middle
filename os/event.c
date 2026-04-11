#include <stdio.h>
#include <string.h>
#include "event.h"

/*
 * event_attr[event_id] 编码格式（unsigned short，16位）：
 *   bit 0      : attr 标志，0=唯一事件 1=可重复事件
 *   bits 3~1   : 保留
 *   bits 15~4  : 唯一事件在 events_list 中的 index+1（0 表示就绪链表中无该节点）
 *
 * 最大支持 events_list_len <= 4095。
 */
#define _ATTR_FLAG(h, eid)         ((h)->event_attr[eid] & 0x0001u)
#define _ATTR_IDX(h, eid)          ((h)->event_attr[eid] >> 4)
#define _ATTR_SET_IDX(h, eid, idx) \
    ((h)->event_attr[eid] = (unsigned short)(((unsigned short)(idx) << 4) | ((h)->event_attr[eid] & 0x000Fu)))
#define _ATTR_CLR_IDX(h, eid) \
    ((h)->event_attr[eid] = (unsigned short)((h)->event_attr[eid] & 0x000Fu))

int event_init(event_handler_t *event_handler,
               unsigned short *event_attr,
               unsigned char event_attr_num,
               event_node_t *events_list,
               int events_list_len)
{
    if (!event_handler || !event_attr || !events_list || events_list_len <= 0) {
        return -1;
    }

    event_handler->event_attr      = event_attr;
    event_handler->event_attr_num  = event_attr_num;
    event_handler->events_list     = events_list;
    event_handler->events_list_len = events_list_len;

    /* 清除所有 attr 的高位（index 部分），保留 attr 标志位 */
    for (int i = 0; i < event_attr_num; i++) {
        event_attr[i] &= 0x0001u;
    }

    /* 将所有节点串成空闲链表（双向，尾不回头） */
    for (int i = 0; i < events_list_len; i++) {
        events_list[i].next = (i + 1 < events_list_len) ? &events_list[i + 1] : NULL;
        events_list[i].prev = (i > 0)                   ? &events_list[i - 1] : NULL;
        memset(&events_list[i].info, 0, sizeof(event_info_t));
    }

    event_handler->header_free = &events_list[0];
    event_handler->tail_free   = &events_list[events_list_len - 1];
    event_handler->free_num    = events_list_len;

    event_handler->header_ready = NULL;
    event_handler->tail_ready   = NULL;
    event_handler->ready_num    = 0;

    return 0;
}

/* ---------- 内部工具：从空闲链表取一个节点 ---------- */
static event_node_t *_alloc_node(event_handler_t *h)
{
    if (!h->header_free) return NULL;

    event_node_t *node = h->header_free;
    h->header_free = node->next;
    if (h->header_free) {
        h->header_free->prev = NULL;
    } else {
        h->tail_free = NULL;
    }
    node->next = NULL;
    node->prev = NULL;
    h->free_num--;
    return node;
}

/* ---------- 内部工具：把节点归还到空闲链表尾部 ---------- */
static void _free_node(event_handler_t *h, event_node_t *node)
{
    memset(&node->info, 0, sizeof(event_info_t));
    node->next = NULL;
    node->prev = h->tail_free;
    if (h->tail_free) {
        h->tail_free->next = node;
    } else {
        h->header_free = node;
    }
    h->tail_free = node;
    h->free_num++;
}

/* ---------- 内部工具：从就绪链表中摘除指定节点 ---------- */
static void _remove_ready(event_handler_t *h, event_node_t *node)
{
    if (node->prev) {
        node->prev->next = node->next;
    } else {
        h->header_ready = node->next;
    }
    if (node->next) {
        node->next->prev = node->prev;
    } else {
        h->tail_ready = node->prev;
    }
    node->next = NULL;
    node->prev = NULL;
    h->ready_num--;
}

/* ---------- 内部工具：把节点追加到就绪链表尾部 ---------- */
static void _append_ready(event_handler_t *h, event_node_t *node)
{
    node->next = NULL;
    node->prev = h->tail_ready;
    if (h->tail_ready) {
        h->tail_ready->next = node;
    } else {
        h->header_ready = node;
    }
    h->tail_ready = node;
    h->ready_num++;
}

/* ---------- 内部工具：移除节点前，若为唯一事件则清除 attr 中的索引记录 ---------- */
static void _untrack_unique(event_handler_t *h, event_node_t *node)
{
    unsigned char eid = node->info.event_id;
    if (eid < h->event_attr_num && _ATTR_FLAG(h, eid) == 0) {
        _ATTR_CLR_IDX(h, eid);
    }
}

int event_push(event_handler_t *event_handler,
               unsigned char event_id,
               void *data,
               int focus)
{
    if (!event_handler) return -1;
    if (event_id >= event_handler->event_attr_num) return -1;

    /* attr==0：唯一事件，通过 event_attr 高位直接 O(1) 定位旧节点，无需遍历 */
    if (_ATTR_FLAG(event_handler, event_id) == 0) {
        int idx = _ATTR_IDX(event_handler, event_id);
        if (idx > 0) {
            event_node_t *old = &event_handler->events_list[idx - 1];
            _remove_ready(event_handler, old);
            _free_node(event_handler, old);
            _ATTR_CLR_IDX(event_handler, event_id);
        }
    }

    /* 队列满时的处理 */
    if (event_handler->free_num == 0) {
        if (!focus) return -1; /* 不强制，丢弃 */
        /* 强制：淘汰就绪链表中最旧的一个节点 */
        event_node_t *oldest = event_handler->header_ready;
        if (!oldest) return -1;
        _untrack_unique(event_handler, oldest);
        _remove_ready(event_handler, oldest);
        _free_node(event_handler, oldest);
    }

    event_node_t *node = _alloc_node(event_handler);
    if (!node) return -1;

    node->info.event_id        = event_id;
    node->info.data            = data;
    node->info.event_timestamp = 0;

    _append_ready(event_handler, node);

    /* 唯一事件：记录新节点在 events_list 中的 index+1 到 event_attr 高位 */
    if (_ATTR_FLAG(event_handler, event_id) == 0) {
        int idx = (int)(node - event_handler->events_list) + 1;
        _ATTR_SET_IDX(event_handler, event_id, idx);
    }

    return 0;
}

int event_pop(event_handler_t *event_handler, event_info_t *info)
{
    if (!event_handler || !info) return -1;
    if (!event_handler->header_ready) return -1;

    event_node_t *node = event_handler->header_ready;
    *info = node->info;

    _untrack_unique(event_handler, node);
    _remove_ready(event_handler, node);
    _free_node(event_handler, node);
    return 0;
}

int event_reset(event_handler_t *event_handler)
{
    if (!event_handler) return -1;

    /* 清除所有 attr 的高位（index），保留 attr 标志位 */
    for (int i = 0; i < event_handler->event_attr_num; i++) {
        event_handler->event_attr[i] &= 0x0001u;
    }

    event_node_t *list = event_handler->events_list;
    int len            = event_handler->events_list_len;

    for (int i = 0; i < len; i++) {
        list[i].next = (i + 1 < len) ? &list[i + 1] : NULL;
        list[i].prev = (i > 0)       ? &list[i - 1] : NULL;
        memset(&list[i].info, 0, sizeof(event_info_t));
    }

    event_handler->header_free = &list[0];
    event_handler->tail_free   = &list[len - 1];
    event_handler->free_num    = len;

    event_handler->header_ready = NULL;
    event_handler->tail_ready   = NULL;
    event_handler->ready_num    = 0;

    return 0;
}

void event_destory(event_handler_t *event_handler)
{
    if (!event_handler) return;
    memset(event_handler, 0, sizeof(event_handler_t));
}

int event_ready_num(event_handler_t *event_handler)
{
    if (!event_handler) return -1;
    return event_handler->ready_num;
}
