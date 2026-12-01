# Host demonstration evidence

The screenshots and JSONL in this directory were captured from the Linux host shim. `console-nominal.png` shows the measured nominal workload, and `console-overload.png` shows injected work and measured misses. `sample-host-overload.jsonl` contains a finite run with the `host-shim` source label. They are not QNX or QEMU evidence.


The local `demo/isochron-demo.mp4` recording shows the running Linux host console, nominal medical workload, stress injection and a scenario change. It has no audio. It is not QNX evidence. The console plots recent slack trends per task; `ipc_ms` and `pulse_ms` are null in host JSON.

The unverified QNX source timestamps pulse receipt and bounds synchronous sends with a 20 ms `TimerTimeout` for SEND and REPLY. The channel does not request `_NTO_CHF_UNBLOCK`, whose behavior can otherwise defer unblocking to the server ([QNX documentation](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.lib_ref/topic/t/timertimeout.html)). These are source-level claims only, pending qcc and target testing. `/dev/isochron` remains a discovery endpoint; telemetry is JSONL on stdout.
