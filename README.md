# Isochron

A deadline observatory for QNX 8.0 developers: a C workload and target agent, a local browser console, and a deterministic timing advisor. It turns measured job completion, wake-up jitter, and slack into a timeline and actionable hypotheses. The included medical, robotics and automotive scenarios are simulations; real-time scheduling is useful when the time at which work completes matters as much as the result.

**Status:** the Linux host shim runs and is tested. QNX SDP 8.0, qcc, and a QNX QEMU image were not available here. The QNX-specific path is source code, not a claimed build or run; compile, security-policy and runtime behavior require verification on a licensed installation. Isochron is a demonstration, not a certified safety tool, a medical device, a vehicle component, or a replacement for a system profiler.

## Run the host demo

Requires Linux, GCC, Python 3 and a modern browser. No Python packages or network services are required. From this repository:

```sh
./scripts/run-demo.sh
# Open http://127.0.0.1:8765
python3 -m unittest discover -s tests -v
```

Select a scenario and toggle **Stress injection**. The C process executes periodic busy workloads and prints measured newline-delimited JSON. Negative slack indicates a deadline miss; the advisor identifies a plausible pattern, not a proven root cause. Switching scenarios or stress restarts the workload and resets counts. The application binds the web server and optional JSONL ingestion to loopback only. It has no authentication; use it only on a trusted machine and do not expose it to an untrusted network.

The host banner says **Isochron host shim — not QNX**. The displayed priority is the configured QNX target priority; Linux does not apply it. IPC and pulse latency are null on Linux. The measured execution time is elapsed time, including preemption and the IPC probe on QNX; it is not CPU time or a certified WCET. Skipped releases after an overrun are not counted as additional misses. Jitter is wake-up lateness from an absolute monotonic release; slack is release + deadline − completion. Timeline and worst slack cover a bounded recent window, while miss counts are cumulative within the current agent run.

## Architecture and QNX evidence

* `target/agent.c`: POSIX periodic workers and QNX conditional code. On QNX, a resource manager attaches `/dev/isochron`, a native channel receives a pulse and synchronous `MsgSend`/`MsgReceive`/`MsgReply` probes, and workers request `SCHED_FIFO` priorities. The device is a discovery endpoint using default I/O handlers; telemetry is exported via JSONL stdout, not through a device read. The round trip is reported as `ipc_ms`. `pulse_ms` is the latest completed per-worker pulse delivery latency, measured from immediately before `MsgSendPulse` to the receiver timestamp; it is null until a pulse is received or if none has been received. No adaptive partitioning is implemented.
* `target/Makefile`: Linux and QNX 8.0 `qcc -Vgcc_ntox86_64` targets. `clock_gettime` and absolute `clock_nanosleep` provide monotonic timing. The synchronous probe uses a 20 ms `TimerTimeout` for both SEND and REPLY states; failed or timed-out probes report null. The channel is created without `_NTO_CHF_UNBLOCK`, which is necessary for this timeout to unblock a received message ([QNX TimerTimeout documentation](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/t/timertimeout.html)). Stdout can still block; this prototype is not production instrumentation.
* `host/server.py`: standard-library HTTP server, loopback JSONL listener, agent process control and bounded history. `host/app.js`: deterministic rules for overload, timer jitter, blocked send and a possible priority-inversion fallback. These are heuristics, not causal proof.
* `docs/codelab.md`, `scripts/qemu-run.md`: instrumentation tutorial and QNX/QEMU setup.

## QNX 8.0 / QEMU x86_64

After obtaining the free non-commercial QNX Everywhere license and installing SDP 8.0 and the QEMU target package, follow [the QEMU runbook](scripts/qemu-run.md). The intended compiler command is `qcc -Vgcc_ntox86_64 -O2 -o isochron-agent-qnx target/agent.c`. It has not yet been compiled with qcc. Resource-manager permissions, real-time priority privileges, and the guest image's security policy may require configuration; verify errors on the actual system. Only label a recording QNX once the agent actually runs there.

## License

MIT; see [LICENSE](LICENSE). No bundled third-party assets or dependencies.
