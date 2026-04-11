#ifndef _TASK_EVENT_H_
#define _TASK_EVENT_H_

typedef struct event_info{
    unsigned char event_id; //事件ID
    unsigned long long event_timestamp; //事件发生时间戳
    void *data; //存储的数据
}event_info_t;

/**
 * @brief 事件节点
 * 
 */
typedef struct event_node{
    event_info_t info;
    struct event_node *next;
    struct event_node *prev;
}event_node_t;

typedef struct {
    unsigned short *event_attr;
    unsigned char event_attr_num;
    event_node_t *events_list;  //事件队列总的节点位置，传入的是一个队列
    int events_list_len;    //事件队列的总数量
    event_node_t *header_free; //空闲事件链表的头
    event_node_t *tail_free; //空闲事件链表的尾
    int free_num;         //空闲任务链表的数量
    event_node_t *header_ready; //就绪事件链表的头
    event_node_t *tail_ready; //就绪事件链表的头
    int ready_num;  //就绪任务链表的数量
}event_handler_t;

/**
 * @brief 初始化事件队列
 * 
 * @param event_handler 被初始化的事件队列句柄
 * @param event_attr 事件属性列表，列表的索引ID表示event_push中的event_id，
 *                   列表索引ID对应的数据为0和1，0表示事件在列表中只能有一个，
 *                   如果有新的相同ID的事件压入，要将旧的事件删除，再把新的事件压入，
 *                   1表示相同的事件可以重复压入队列
 * @param event_attr_num 表示有多少个事件属性，也同时表示有多个事件
 * @param events_list 事件列表队列，需要外部传入
 * @param events_list_len 事件队列的总数量
 * @return int 0:成功 -1:失败
 */
int event_init(event_handler_t *event_handler,unsigned short *event_attr,unsigned char event_attr_num,event_node_t *events_list,int events_list_len);


/**
 * @brief 弹出最旧的事件数据
 * 
 * @param event_handler 事件队列句柄
 * @param info 获取事件数据的参数
 * @return int 0:获取成功 -1:获取失败
 */
int event_pop(event_handler_t *event_handler,event_info_t *info);

/**
 * @brief 将事件压到事件队列中
 * 
 * @param event_handler 事件队列句柄
 * @param event_id 事件id
 * @param data 事件数据
 * @param focus 是否强制压入事件，0：不强制压入事件，如果事件队列满了就丢弃
 * @return int 0:压入成功，-1：压入失败
 */
int event_push(event_handler_t *event_handler,unsigned char event_id,void *data,int focus);

/**
 * @brief 清空事件队列，恢复到初始化状态
 * 
 * @param event_handler 事件队列句柄
 * @return int 0:成功 -1：失败
 */
int event_reset(event_handler_t *event_handler);

/**
 * @brief 销毁事件队列
 * 
 * @param event_handler 事件队列句柄
 * @return int 0:成功
 */
void event_destory(event_handler_t *event_handler);


/**
 * @brief 获取当前任务队列已经有的事件数量
 * 
 * @param event_handler 事件句柄
 * @return int >=0:事件数量，-1:获取失败
 */
int event_ready_num(event_handler_t *event_handler);

#endif