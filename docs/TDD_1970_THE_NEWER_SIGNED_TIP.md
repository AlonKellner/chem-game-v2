# Stage 1970: a tip signed later takes the older one's place in the queue

A sign-off queues its tip by itself (`tools/land.py queue-signed`, Stage 1018). Where its branch was queued already it left the entry as
it was, whatever tip that held: on 2027-01-02 Stage 1889 was signed a second time, and its older tip stayed in the queue (the Judge).

**Now** the tip signed later takes the older one's place: its place in the order, its priority and what it was tied to are kept. The checks
are those of any tip queued so (the records' scope, the conflicts with main and with the branches ahead of it, its own gate).

**Left as it is**, as before:
- where the queued tip holds the signed one (the sign-off's own commit on it, the session's later land);
- where a later request queued it;
- where a check refuses the new tip: the older one is signed too, and keeps its place.

A train that carries the older tip lands it, and the newer stays queued for the next (`dequeued_at`, Stage 1273, unchanged).

## Tests

`land.py self-test` (`self_test_1970`), on a queue of three: the place, priority and time kept and the new request written; the branches
ahead alone asked for conflicts; the three that change nothing. With the rule as it was it fails at the first.
