# AOF writer

## Structure (AOF writer's perspective)
- 32 queues (one per shard), each guarded by its own mutex, 1 atomic stop flag
    - Each key lives in exactly one shard, so per-shard queues preserve per-key order (all replay needs)
    - No condition variable, no has_work flag
    - The writer locks each queue's mutex only while draining it, never across write() or fsync()
- Loop (while !stop):
    - sleep_for(10ms)
    - drain all 32 queues into a local buffer (pop until each is empty)
    - if the buffer has data: write() it to the AOF file (→ page cache), clear the buffer, set dirty = true
    - if dirty and now >= next_fsync: fsync() the AOF file (→ disk), set dirty = false, next_fsync += 1s
- next_fsync: steady_clock time point, set to now() + 1s before the loop
- dirty: plain bool, true if data was written since the last fsync

Writes to the OS's page cache every 10ms, syncs this page cache with the disk every 1s. If this crashes, the OS will sync this for us.

## Structure (store's perspective)
- Each shard has its own queue
- After a write operation, the shard pushes to its queue while still holding the shard lock
    - Shard lock means only one producer at a time, but the writer pops concurrently, so the push also takes that queue's mutex
    - Lock order is always shard -> queue; the writer only takes queue locks, so no deadlock
- Nothing else: no flag, no notify

## Durability
- Process crash: lose at most ~10ms of writes (still in queues)
- Power loss: lose at most ~1s of writes (written but not fsynced)

## Shutdown
- Stop all shards from accepting writes FIRST (otherwise pushes after the final drain are lost)
- stop = true
- Writer exits the loop, drains all 32 queues one final time, write(), fsync, closes the file

## Logging structure
- Read based commands (get, exists, type) don't need to be written. 
- Only successful commands need to be written.  
- Set, del, incr and decr are the only ones that need to be handled. 
    - each of these can be logged as the key and its value afterwards (null if it was deleted).
    - set :5 :1 -> `:5 :1`
    - incr :5 -> `:5 <new value from incr>`
    - decr :5 -> `:5 <new value from decr>`
    - del :5 -> `:5 _`
- So each line in the logfile can simply be "<key> <value_or_null>", e.g. `$"a" :5`. Value_util::to_request_string formats each side.
- The reader turns these back into commands: a value becomes SET key value, and `_` becomes DEL key (a command's args can't hold null). See aof_reader_overview.md.

## Stretch goals 
- From what I've looked at, each queue being lock free is likely more performant. However I'm yet to look into lock free data structures so I'm unsure how to implement this. It'd be a fun problem, I want to do it, but for now I just want to get this to work.
