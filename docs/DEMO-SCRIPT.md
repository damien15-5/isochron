# Isochron demo script — 120 seconds

A silent Linux host recording is available at `../../demo/isochron-demo.mp4`; the table below is an optional narrated submission script. Record actual running application footage; no music. Do not show a QNX label unless the licensed QNX agent is running. These directions use the currently verified Linux host shim. If QNX is subsequently verified, replace the host section with real QNX/QEMU footage and identify the target accurately. The competition requires a public YouTube video under three minutes; upload is a human step.

| Time | Picture | Voiceover |
|---|---|---|
| 0–15 s | Open the nominal console. Show HOST SHIM status. | “A real-time system can return the right answer and still be too late. Isochron makes that missing dimension visible. This recording uses our Linux host shim; it is not QNX.” |
| 15–35 s | Point to medical pack, task cards and deadline timeline. | “Each simulated periodic task reports its period, deadline, execution time, wake-up jitter and slack. Slack is the time remaining at completion. This is an instrument for developers, not a certified medical or vehicle system.” |
| 35–65 s | Toggle Stress injection; wait for orange points and advisor. | “Now I inject a burst of work. These orange points are actual measured deadline misses. The on-box advisor sees that execution consumed the budget and suggests where to investigate. Its rules produce hypotheses, not a claim of root cause.” |
| 65–85 s | Switch robotics and automotive, then return to nominal. | “The same view works across simulated robotics and automotive loops, where predictable response matters. The scenario switch resets the workload so each run starts clean.” |
| 85–110 s | Show `target/agent.c` QNX branch and runbook. | “The QNX 8 target source adds a resource manager, native message passing, a pulse and real-time thread priorities. The source measures pulse delivery and a synchronous message round trip separately, with a bounded synchronous probe; both remain unverified on QNX. We provide qcc and QEMU steps; this source still needs verification with a licensed SDP installation.” |
| 110–120 s | Return to dashboard. | “Isochron brings deadline behavior into focus, so developers can investigate timing before it becomes a system failure.” |

For the final submission, check the rules on device footage and record the actual target if QNX becomes available. Do not imply a QNX run from the host recording.
