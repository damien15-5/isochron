# Codelab: observe a QNX periodic deadline

**Goal:** instrument a periodic thread with an absolute release, then see a real miss and its slack in Isochron. Allow 20 minutes after QNX SDP 8.0 and a QEMU x86_64 image are installed. You can first try the same math on Linux with the clearly labelled host shim. This is a simulation, not safety-certified software.

## 1. Establish a release and deadline

In `target/agent.c`, inspect `run_task`. Each job has a period and relative deadline. At release, record `start = ns()` using `CLOCK_MONOTONIC`. Compute the absolute deadline from the scheduled release, not the actual wake-up. After work, record `end = ns()`:

```c
jitter_ms = (start - release) / 1e6;
exec_ms = (end - start) / 1e6;
slack_ms = (release + deadline_ms * 1000000LL - end) / 1e6;
if (slack_ms < 0) misses++;
```

Using the scheduled release includes a late wake-up in the deadline calculation. A positive slack is remaining margin; a negative value means completion was late. The agent advances by an absolute period and skips expired releases so it does not build an unbounded backlog.

## 2. Build and run

For the host, run `./scripts/run-demo.sh` and open http://127.0.0.1:8765. For a QNX 8.0 QEMU target, follow [the runbook](../scripts/qemu-run.md), including the `qcc` build and SSH bridge. The QNX path has not yet been validated on a licensed installation. On QNX, the agent requests FIFO priorities, attaches a resource manager, and measures a synchronous message round trip. Verify any runtime errors rather than assuming privileges were granted.

## 3. Cause and explain a miss

On Linux select Medical, observe the nominal positive slack, then toggle **Stress injection**. In QNX external mode, start the guest with `--scenario 0 --overload`. The generator adds work for a burst of jobs. Orange points below the zero line and negative slack are measured misses; the advisor compares execution and jitter to deadline and suggests an investigation. The advisor is deterministic and cannot prove root cause. Turn stress off or restart without `--overload` to recover.

## 4. Extend the instrumentation

Replace the demo busy loop with the operation to study, preserving release/start/end timestamps and the JSONL fields printed in `run_task`. Avoid blocking output in a hard real-time production thread: queue bounded records to a lower-priority exporter, account for dropped samples, and use a separate trace to investigate scheduling and priority inversion. Check `pthread_setschedparam` results and QNX policy/abilities. QNX documentation: [message passing](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.getting_started/topic/s1_msg.html), [qcc](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/q/qcc.html).
