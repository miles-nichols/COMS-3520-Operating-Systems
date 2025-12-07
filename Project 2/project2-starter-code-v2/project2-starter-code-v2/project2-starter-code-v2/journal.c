//Descripstion of implementation in readme.txt!

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>
#include "journal.h"

// Replaced the 'int' flags with semaphores for concurrency control
sem_t sem_write_data;
sem_t sem_journal_txb;
sem_t sem_journal_bitmap;
sem_t sem_journal_inode;
sem_t sem_journal_txe;
sem_t sem_write_bitmap;
sem_t sem_write_inode;

// struct for circular buffer 
typedef struct {
    int buffer[BUFFER_SIZE];
    int head;
    int tail;
    int count;
    // mutex to protect buffer access
    pthread_mutex_t mutex;
    // condition variable to wait when buffer is full
    pthread_cond_t not_full;
    // condition variable to wait when buffer is empty
    pthread_cond_t not_empty;
} circular_buffer_t;

circular_buffer_t buf_request;      // Buffer 1
circular_buffer_t buf_journal_md;   // Buffer 2
circular_buffer_t buf_commit;       // Buffer 3

void init_buffer(circular_buffer_t *cb) {
    // set initial indices and count to zero
    cb->head = 0;
    cb->tail = 0;
    cb->count = 0;
    // initialize synchronization primitives
    pthread_mutex_init(&cb->mutex, NULL);
    pthread_cond_init(&cb->not_full, NULL);
    pthread_cond_init(&cb->not_empty, NULL);
}

void buffer_put(circular_buffer_t *cb, int write_id) {
    // lock the mutex before accessing shared data
    pthread_mutex_lock(&cb->mutex);
    // wait loop if the buffer is currently full
    while (cb->count == BUFFER_SIZE) {
        if (cb == &buf_journal_md) {
            // test print
            printf("thread stuck because of full buffer\n");
        }
        // sleep until consumer signals not full
        pthread_cond_wait(&cb->not_full, &cb->mutex);
    }
    // place data at the tail index
    cb->buffer[cb->tail] = write_id;
    // update tail index wrapping around if needed
    cb->tail = (cb->tail + 1) % BUFFER_SIZE;
    // increment item count
    cb->count++;
    // signal that buffer is not empty
    pthread_cond_signal(&cb->not_empty);
    // unlock the mutex
    pthread_mutex_unlock(&cb->mutex);
}

int buffer_get(circular_buffer_t *cb) {
    int write_id;
    // lock the mutex before accessing shared data
    pthread_mutex_lock(&cb->mutex);
    // wait loop if the buffer is currently empty
    while (cb->count == 0) {
        // sleep until producer signals not empty
        pthread_cond_wait(&cb->not_empty, &cb->mutex);
    }
    // retrieve data from the head index
    write_id = cb->buffer[cb->head];
    // update head index wrapping around if needed
    cb->head = (cb->head + 1) % BUFFER_SIZE;
    // decrement item count
    cb->count--;
    // signal that buffer is not full
    pthread_cond_signal(&cb->not_full);
    // unlock the mutex
    pthread_mutex_unlock(&cb->mutex);
    return write_id;
}


// Thread 1: Handles Data Write & Metadata Journaling
void *worker_journal_metadata(void *arg) {
    while (1) {
        // fetch request id from the first buffer
        int id = buffer_get(&buf_request);

        // start async writes for data and journal metadata
        issue_write_data(id);
        issue_journal_txb(id);
        issue_journal_bitmap(id);
        issue_journal_inode(id);

        // wait for all previous writes to finish
        sem_wait(&sem_write_data);
        sem_wait(&sem_journal_txb);
        sem_wait(&sem_journal_bitmap);
        sem_wait(&sem_journal_inode);

        // pass the id to the next stage buffer
        buffer_put(&buf_journal_md, id);
    }
    return NULL;
}

// Thread 2: Handles Journal Commit (TXE)
void *worker_journal_commit(void *arg) {
    while (1) {
        // fetch id from the metadata buffer
        int id = buffer_get(&buf_journal_md);

        // write the transaction end block
        issue_journal_txe(id);
        // wait for the commit block to finish writing
        sem_wait(&sem_journal_txe);

        // pass the id to the checkpoint buffer
        buffer_put(&buf_commit, id);
    }
    return NULL;
}

// Thread 3: Handles Checkpoint Metadata
void *worker_checkpoint(void *arg) {
    while (1) {
        // fetch id from the commit buffer
        int id = buffer_get(&buf_commit);

        // write real metadata to final disk location
        issue_write_bitmap(id);
        issue_write_inode(id);

        // wait for checkpoint writes to finish
        sem_wait(&sem_write_bitmap);
        sem_wait(&sem_write_inode);

        // mark the entire transaction as complete
        write_complete(id);
    }
    return NULL;
}

/* This function can be used to initialize the buffers and threads.
 */
void init_journal() {
    // Initialize buffers
    init_buffer(&buf_request);
    init_buffer(&buf_journal_md);
    init_buffer(&buf_commit);

    // Initialize semaphores
    // set all semaphores to zero initially
    sem_init(&sem_write_data, 0, 0);
    sem_init(&sem_journal_txb, 0, 0);
    sem_init(&sem_journal_bitmap, 0, 0);
    sem_init(&sem_journal_inode, 0, 0);
    sem_init(&sem_journal_txe, 0, 0);
    sem_init(&sem_write_bitmap, 0, 0);
    sem_init(&sem_write_inode, 0, 0);

    // Create worker threads
    pthread_t t1, t2, t3;
    pthread_create(&t1, NULL, worker_journal_metadata, NULL);
    pthread_create(&t2, NULL, worker_journal_commit, NULL);
    pthread_create(&t3, NULL, worker_checkpoint, NULL);
}

/* This function is called by the file system to request writing data to
 * persistent storage.
 */
void request_write(int write_id) {
    // Simply put the request into Buffer 1 to start the pipeline
    buffer_put(&buf_request, write_id);
}
/* This function is called by the block service when writing the txb block
 * to persistent storage is complete (e.g., it is physically written to 
 * disk).
 */
void journal_txb_complete(int write_id) {
    sem_post(&sem_journal_txb);
}

void journal_bitmap_complete(int write_id) {
    sem_post(&sem_journal_bitmap);
}

void journal_inode_complete(int write_id) {
    sem_post(&sem_journal_inode);
}

void write_data_complete(int write_id) {
    sem_post(&sem_write_data);
}

void journal_txe_complete(int write_id) {
    sem_post(&sem_journal_txe);
}

void write_bitmap_complete(int write_id) {
    sem_post(&sem_write_bitmap);
}

void write_inode_complete(int write_id) {
    sem_post(&sem_write_inode);
}