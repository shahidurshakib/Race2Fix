# Synchronization concepts

## Process synchronization
- Definition: Rules that order access to shared resources.
- Example: Two threads updating one balance take the same lock.
- Common mistake: Locking writes but not the matching reads.
- See it: All labs

## Concurrency
- Definition: Tasks make progress during overlapping periods, even on one CPU.
- Example: pthread_create(&t, NULL, worker, &arg);
- Common mistake: Passing the address of a changing loop variable.
- See it: All labs

## Race condition
- Definition: A result that depends on timing.
- Example: Two threads run counter++.
- Common mistake: Believing one correct run proves safety.
- See it: Demo: Race condition

## Atomicity
- Definition: A step that others cannot see half done.
- Example: A mutex makes a group of steps behave as one to other lock users.
- Common mistake: Assuming one line of C is one atomic step.
- See it: Race lab

## Load, add, store
- Definition: The three parts of counter++.
- Example: A loads 5, B loads 5, A stores 6, B stores 6. One update is lost.
- Common mistake: Thinking volatile fixes this. It does not.
- See it: Demo: Race condition

## Mutex
- Definition: A lock that only its owner releases.
- Example: pthread_mutex_lock(&m); counter++; pthread_mutex_unlock(&m);
- Common mistake: Returning early without unlocking.
- See it: Demo: Race fixed

## Binary semaphore
- Definition: A semaphore used with values 0 and 1.
- Example: sem_init(&s, 0, 1); sem_wait(&s); sem_post(&s);
- Common mistake: Treating it as a mutex: it has no owner.
- See it: Benchmark

## Counting semaphore
- Definition: A count of available permits.
- Example: empty starts at BUFFER (free slots), full at 0 (no items).
- Common mistake: Wrong initial value, which blocks everyone or allows overflow.
- See it: Producer-Consumer lab

## Producer-Consumer
- Definition: Producers add to and consumers remove from a bounded buffer.
- Example: sem_wait(&empty); lock; put; unlock; sem_post(&full);
- Common mistake: Taking the mutex before sem_wait: the sleeper holds the lock others need.
- See it: Demo: Producer-Consumer

## Deadlock
- Definition: Threads wait on each other and none can proceed.
- Example: A holds X and wants Y; B holds Y and wants X.
- Common mistake: Taking locks in different orders.
- See it: Demo: Deadlock

## Four deadlock conditions
- Definition: Mutual exclusion, hold and wait, no preemption, circular wait. All must hold.
- Example: Removing any one prevents deadlock.
- Common mistake: Thinking one condition alone causes it.
- See it: Dining lab

## Dining Philosophers
- Definition: Five threads each need two neighbouring forks.
- Example: Lock the lower-numbered fork first: no circular wait.
- Common mistake: Everyone taking the left fork first.
- See it: Demo: Deadlock prevented

## Readers-Writers
- Definition: Readers may share; a writer needs exclusive access.
- Example: Several reads overlap, then one write runs alone.
- Common mistake: Letting new readers pass a waiting writer forever.
- See it: Readers-Writers lab

## Starvation
- Definition: A thread waits while others keep progressing.
- Example: A writer behind a stream of readers.
- Common mistake: Calling it deadlock: here others still progress.
- See it: Demo: Starvation

## Fairness
- Definition: A policy that gives waiters a turn.
- Example: Tickets served in arrival (FIFO) order.
- Common mistake: Assuming a plain mutex is FIFO.
- See it: Demo: Fair access

## Spinlock
- Definition: A lock that loops until it is free.
- Example: pthread_spin_lock(&s); total++; pthread_spin_unlock(&s);
- Common mistake: Sleeping or doing long work while holding it.
- See it: Benchmark

## Mutex vs semaphore vs spinlock
- Definition: Owned lock; permit counter; busy-waiting lock.
- Example: Choose by purpose and wait length, then measure.
- Common mistake: Claiming one is always fastest.
- See it: Benchmark

## ThreadSanitizer
- Definition: A compiler tool that tracks the order of memory accesses.
- Example: gcc -fsanitize=thread. It reports unordered accesses where one is a write.
- Common mistake: Treating a clean run as proof, or expecting it to find starvation.
- See it: Race lab button

## Helgrind
- Definition: A Valgrind tool for races and lock-order problems.
- Example: valgrind --tool=helgrind ./race2fix race unsafe 2 100
- Common mistake: Running it on a ThreadSanitizer build.
- See it: make helgrind (command line)
