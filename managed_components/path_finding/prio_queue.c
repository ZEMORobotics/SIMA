#include "prio_queue.h"
#include "esp_log.h"
#include "map.h"

#define TAG "prio_queue"

static inline bool worse(QueueItem a, QueueItem b) {
  if (a.f_cost != b.f_cost)
      return a.f_cost > b.f_cost;    
  return a.g_cost > b.g_cost;        
}

void pq_init(PriorityQueue *pq) {
  QueueItem *tmp;
  tmp = (QueueItem *) malloc(sizeof(QueueItem));
  if (tmp == NULL) {
    ESP_LOGE(TAG, "pq_init: allocation fail");
    abort();
  }
  pq->items = tmp;
  pq->size = 0;
}

void heapify_up(PriorityQueue *pq, uint16_t index) {
  if (index) {
    uint16_t parent = (index - 1) / 2;
    if (worse(pq->items[parent], pq->items[index])) {
      SWAP(&pq->items[parent], &pq->items[index]);
      heapify_up(pq, parent);
    }
  }
}

void enqueue(PriorityQueue *pq, int16_t n, uint16_t f_cost, uint16_t g_cost) {
  if (pq->size == MAX_SIZE) {
    ESP_LOGE(TAG, "enqueue: Queue full");
    return;
  }
  
  pq->items[pq->size].num = n;
  pq->items[pq->size].f_cost = f_cost;
  pq->items[pq->size++].g_cost = g_cost;
  QueueItem *tmp = (QueueItem *) realloc(pq->items, (pq->size + 1) * sizeof(QueueItem));
  if (tmp == NULL) {
    ESP_LOGE(TAG, "enqueue: reallocation fail");
    abort();
  }
  pq->items = tmp;
  heapify_up(pq, pq->size - 1);
}

void heapify_down(PriorityQueue *pq, uint16_t index) {
  uint16_t smallest = index;
  uint16_t left = 2 * index + 1;
  uint16_t right = 2 * index + 2;

  if (left < pq->size
      && worse(pq->items[smallest], pq->items[left]))
    smallest = left;
  
  if (right < pq->size
      && worse(pq->items[smallest], pq->items[right]))
    smallest = right;

  if (smallest != index) {
    SWAP(&pq->items[index], &pq->items[smallest])
    heapify_down(pq, smallest);
  }
}

int16_t dequeue(PriorityQueue *pq) {
  if (!pq->size) {
    ESP_LOGE(TAG, "dequeue: Queue empty");
    abort();
  }

  int16_t item = pq->items[0].num;
  pq->items[0] = pq->items[--pq->size];
  QueueItem *tmp;
  tmp = (QueueItem *) realloc(pq->items, (pq->size + 1) * sizeof(QueueItem));
  if (tmp == NULL) {
    ESP_LOGE(TAG, "dequeue: reallocation fail");
    abort();
  }
  pq->items = tmp;
  heapify_down(pq, 0);
  return item;
}

int16_t peek(PriorityQueue *pq) {
  if (!pq->size) {
    ESP_LOGE(TAG, "Queue empty");
    abort();
  }
  return pq->items[0].num;
}

uint8_t empty(PriorityQueue *pq) {
  if (!(pq->size))
    return 1;
  else
    return 0;
}

void delete(PriorityQueue *pq) {
  free(pq->items);
  pq->items = NULL;
}