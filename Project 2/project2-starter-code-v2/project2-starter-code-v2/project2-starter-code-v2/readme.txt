Journaling System Implementation

This project simulates a file system journaling system using three worker threads and a producer-consumer pipeline. 
It ensures data consistency by logging transactions before writing to the final disk location.

Implementation Details
Synchronization
Replaced integer flags with POSIX Semaphores (sem_t) to handle disk I/O coordination.

Used Mutexes and Condition Variables to protect the shared circular buffers and manage thread blocking.

The Pipeline (3 Stages)
Journal Metadata (Thread 1): Writes the data block and journal metadata (TXB, Bitmap, Inode). Blocks until these are safe on disk.

Journal Commit (Thread 2): Issues the "Transaction End" (TXE) block. This is the atomic commit point.

Checkpoint (Thread 3): Writes the metadata to its final location (Checkpointing) and marks the transaction complete.

Circular Buffers
I implemented buf_request, buf_journal_md, and buf_commit as circular buffers. Threads block if they try to push to a full buffer or pull from an empty one.

Test Analysis
I ran a test with 16 rapid write requests.
Handling Saturation: The log shows thread stuck because of full buffer. 
This confirms my flow control works: when the disk was slow (Delayed TXE), the buffers filled up, 
and the previous pipeline stages correctly paused.

Successful Completion: Once the slow operation finished, the threads unblocked, the backlog cleared, 
and all 16 writes finished with test write complete.

Output:
requesting test write 0
requesting test write 1
requesting test write 2
requesting test write 3
requesting test write 4
requesting test write 5
requesting test write 6
requesting test write 7
requesting test write 8
requesting test write 9
issue write data 0
issue journal txb 0
issue journal bitmap 0
issue journal inode 0
issue write data 1
issue journal txb 1
requesting test write 10
issue journal bitmap 1
issue journal inode 1
issue journal txe 0
issue write data 2
issue journal txb 2
issue journal bitmap 2
issue journal inode 2
issue write data 3
issue journal txb 3
issue journal bitmap 3
issue journal inode 3
issue write data 4
issue journal txb 4
issue journal bitmap 4
issue journal inode 4
issue write data 5
issue journal txb 5
issue journal bitmap 5
issue journal inode 5
issue write data 6
issue journal txb 6
issue journal bitmap 6
issue journal inode 6
issue write data 7
issue journal txb 7
issue journal bitmap 7
issue journal inode 7
issue write data 8
issue journal txb 8
requesting test write 11
requesting test write 12
requesting test write 13
requesting test write 14
requesting test write 15
issue journal bitmap 8
issue journal inode 8
issue write data 9
issue journal txb 9
issue journal bitmap 9
issue journal inode 9
thread stuck because of full buffer
Delayed TXE complete for 0
issue journal txe 1
issue journal txe 2
issue journal txe 3
issue journal txe 4
issue journal txe 5
issue journal txe 6
issue journal txe 7
issue journal txe 8
issue write data 10
issue journal txb 10
issue journal bitmap 10
issue journal inode 10
issue write data 11
issue journal txb 11
issue journal bitmap 11
issue journal inode 11
issue write data 12
issue journal txb 12
issue journal bitmap 12
issue journal inode 12
issue write data 13
issue journal txb 13
issue journal bitmap 13
issue journal inode 13
issue write data 14
issue journal txb 14
issue journal bitmap 14
issue journal inode 14
issue write data 15
issue journal txb 15
issue journal bitmap 15
issue journal inode 15
issue write bitmap 0
issue write inode 0
test write complete 0
issue write bitmap 1
issue write inode 1
test write complete 1
issue write bitmap 2
issue journal txe 9
issue journal txe 10
issue journal txe 11
issue write inode 2
test write complete 2
issue write bitmap 3
issue write inode 3
test write complete 3
issue write bitmap 4
issue write inode 4
test write complete 4
issue write bitmap 5
issue write inode 5
test write complete 5
issue write bitmap 6
issue write inode 6
test write complete 6
issue write bitmap 7
issue write inode 7
test write complete 7
issue write bitmap 8
issue write inode 8
test write complete 8
issue write bitmap 9
issue write inode 9
test write complete 9
issue write bitmap 10
issue journal txe 12
issue journal txe 13
issue journal txe 14
issue journal txe 15
issue write inode 10
test write complete 10
issue write bitmap 11
issue write inode 11
test write complete 11
issue write bitmap 12
issue write inode 12
test write complete 12
issue write bitmap 13
issue write inode 13
test write complete 13
issue write bitmap 14
issue write inode 14
test write complete 14
issue write bitmap 15
issue write inode 15
test write complete 15