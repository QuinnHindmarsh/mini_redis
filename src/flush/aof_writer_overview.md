# AOF writer

## Structure (AOF writer's perspective)
- 32 SPSC queues (one per shard), 1 atomic stop flag
    - Each key lives in exactly one shard, so per-shard queues preserve per-key order (all replay needs)
    - No condition variable, no mutex, no has_work flag
- Loop (while !stop):
    - sleep_for(10ms)
    - drain all 32 queues into a local buffer (pop until each is empty)
    - if the buffer has data: write() it to the AOF file (→ page cache), clear the buffer, set dirty = true
    - if dirty and now >= next_fsync: fsync() the AOF file (→ disk), set dirty = false, next_fsync = now + 1s
- next_fsync: steady_clock time point, set to now() + 1s before the loop
- dirty: plain bool, true if data was written since the last fsync

Writes to the OS's page cache every 10ms, syncs this page cache with memory every 1s. If this crashes, the OS will sync this for us.

## Structure (store's perspective)
- Each shard has its own queue
- After a write operation, the shard pushes to its queue while still holding the shard lock
    - Shard lock means only one producer at a time, so no extra queue lock is needed
- Nothing else: no flag, no notify, no lock beyond the shard's own

## Durability
- Process crash: lose at most ~10ms of writes (still in queues)
- Power loss: lose at most ~1s of writes (written but not fsynced)

## Shutdown
- Stop all shards from accepting writes FIRST (otherwise pushes after the final drain are lost)
- stop = true
- Writer exits the loop, drains all 32 queues one final time, write(), fsync, closes the file

## Logging structure
- Read based commands (get, type, exists, type) dont need to be written. 
- Only succesful commands need to be writen.  
- Set, del, incr and decr are the only ones that need to be handled. 
    - each of these can be represented as a set.
    - del :5 = set :5 _ 
    - incr :5 = set :5 <new value from incr>
    - decr :5 = set :5 <new value from decr>
- So each line in the logfile can simply be "<value>, <value_or_null>. There already exists Value_util::to_string we can use for this

