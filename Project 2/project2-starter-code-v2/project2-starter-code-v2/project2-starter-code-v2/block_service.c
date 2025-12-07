#include <stdio.h>
#include <unistd.h> // for sleep
#include <pthread.h>
#include "journal.h"

// Standard pass-throughs
void issue_journal_txb(int write_id) {
    printf("issue journal txb %d\n", write_id);
    journal_txb_complete(write_id);
}

void issue_journal_bitmap(int write_id) {
    printf("issue journal bitmap %d\n", write_id);
    journal_bitmap_complete(write_id);
}

void issue_journal_inode(int write_id) {
    printf("issue journal inode %d\n", write_id);
    journal_inode_complete(write_id);
}

void issue_write_data(int write_id) {
    printf("issue write data %d\n", write_id);
    write_data_complete(write_id);
}

void issue_write_bitmap(int write_id) {
    printf("issue write bitmap %d\n", write_id);
    write_bitmap_complete(write_id);
}

void issue_write_inode(int write_id) {
    printf("issue write inode %d\n", write_id);
    write_inode_complete(write_id);
}

// -----------------------------------------------------------
// TEST LOGIC FOR TXE
// -----------------------------------------------------------

// Global flags for testing
int is_first_txe = 1;
int saved_write_id;

// Thread to simulate delay
void *delayed_completion(void *arg) {
    int id = *((int*)arg);
    sleep(1); // Sleep for 1 second 
    printf("Delayed TXE complete for %d\n", id);
    journal_txe_complete(id);
    return NULL;
}

void issue_journal_txe(int write_id) {
    printf("issue journal txe %d\n", write_id);

    // Simulate delay on the first call only
    if (is_first_txe) {
        is_first_txe = 0;
        saved_write_id = write_id;
        pthread_t t;
        // Create a thread that sleeps before calling complete
        pthread_create(&t, NULL, delayed_completion, &saved_write_id);
    } else {
        journal_txe_complete(write_id);
    }
}

// #include <stdio.h>
// #include "journal.h"

// void issue_journal_txb(int write_id) {
// 	printf("issue journal txb %d\n", write_id);
// 	journal_txb_complete(write_id);
// }

// void issue_journal_bitmap(int write_id) {
// 	printf("issue journal bitmap %d\n", write_id);
// 	journal_bitmap_complete(write_id);
// }

// void issue_journal_inode(int write_id) {
// 	printf("issue journal inode %d\n", write_id);
// 	journal_inode_complete(write_id);
// }

// void issue_write_data(int write_id) {
// 	printf("issue write data %d\n", write_id);
// 	write_data_complete(write_id);
// }

// void issue_journal_txe(int write_id) {
// 	printf("issue journal txe %d\n", write_id);
// 	journal_txe_complete(write_id);
// }

// void issue_write_bitmap(int write_id) {
// 	printf("issue write bitmap %d\n", write_id);
// 	write_bitmap_complete(write_id);
// }

// void issue_write_inode(int write_id) {
// 	printf("issue write inode %d\n", write_id);
// 	write_inode_complete(write_id);
// }
