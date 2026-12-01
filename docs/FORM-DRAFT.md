# Devpost submission draft

**Project name:** Isochron

**Tagline:** A deadline observatory that turns real-time task timing into visible misses, measured slack, and actionable QNX investigation hypotheses.

**Category:** Developer Tooling & Host Tools

**Built with:** C, POSIX, Python 3 standard library, HTML/CSS/JavaScript; QNX 8.0, qcc/SDP 8.0 and QEMU x86_64 targeted but not yet verified.

**Repository:** https://github.com/damien15-5/isochron (placeholder until published)

**YouTube:** [insert public under-three-minute video URL after recording and uploading]

**Codelab:** https://github.com/damien15-5/isochron/blob/main/docs/codelab.md (after publication)

**Team:** Damien (Ezeani Chukwuebuka Damien), xavorian01@gmail.com

## Inspiration
A correct result that arrives too late can still be a system failure. Developers learning real-time systems need a clear way to connect timing margins, scheduling behavior and deadline misses.

## What it does
Isochron observes simulated periodic medical, robotics and automotive tasks. It shows measured execution, wake-up jitter, deadline slack, cumulative misses and an event timeline. A deterministic on-box advisor highlights plausible overload, jitter, blocked-send or priority-inversion patterns and suggests what to inspect next. These are hypotheses, not proofs. The simulations are demonstrations, not certified devices.

## How we built it
A C workload uses absolute monotonic releases and emits JSON lines. A dependency-free Python server and browser console display a bounded sample history. A QNX-specific source branch implements a resource-manager endpoint, native synchronous messages and a pulse, and requests FIFO thread priorities. The Linux shim provides honest host evidence without pretending to be QNX. The QNX source and QEMU instructions await a licensed SDP build and runtime check.

## Challenges
Measuring deadlines against scheduled release, rather than wake-up, prevents late wake-ups from disappearing from slack. Presenting suspicions without claiming causation also matters: a few timing signals cannot prove priority inversion or a blocked server.

## Accomplishments
A running host demo with real load injection, a responsive console, Linux integration tests, target-specific C source, and a practical instrumentation codelab. QNX compilation and execution remain unverified.

## What we learned
Execution time, wake-up delay and IPC latency answer different questions. A chart is only trustworthy when its source, units and measurement limits are explicit.

## What's next
Verify the QNX 8.0 build and QEMU run, measure pulse latency, bound message sends with TimerTimeout, decouple real-time work from output, and add trace correlation and adaptive-partition visibility.

## Evidence of QNX use
`target/agent.c` has `__QNX__` branches for `resmgr_attach`, `MsgSend`, `MsgReceive`, `MsgReply`, `MsgSendPulse`, channel setup and FIFO priority requests; `target/Makefile` has a qcc target. `scripts/qemu-run.md` describes the intended guest and toolchain. These are source-level evidence only until qcc and QEMU are actually run. `host/` is a Linux host tool intended to analyze the agent's QNX 8.0 telemetry.

**QNX version / target / toolchain:** Intended QNX 8.0 / QEMU x86_64 / qcc from SDP 8.0; not yet verified.

**Current demonstrated platform:** Linux host shim, GCC and Python 3.
