#ifndef PRIO_QUEUE_H
#define PRIO_QUEUE_H

#include <stdlib.h>

#define MAX_SIZE 1200
#define SWAP(A, B) do { \
              QueueItem temp = *A; \
              *A = *B; \
              *B = temp; \
            } while (0);

typedef struct queue_item {
  int16_t num;
  uint16_t f_cost;
  uint16_t g_cost;
} QueueItem;

typedef struct prio_queue {
  QueueItem *items;
  uint16_t size;
} PriorityQueue;

void pq_init(PriorityQueue *pq);
void heapify_up(PriorityQueue *pq, uint16_t index);
void enqueue(PriorityQueue *pq, int16_t n, uint16_t f_cost, uint16_t g_cost);
void heapify_down(PriorityQueue *pq, uint16_t index);
int16_t dequeue(PriorityQueue *pq);
int16_t peek(PriorityQueue *pq);
uint8_t empty(PriorityQueue *pq);
void delete(PriorityQueue *pq);

#endif // PRIO_QUEUE_H

