# QNX 8.0 / QEMU x86_64 runbook

These steps are **unverified on this machine**: SDP, qcc, QEMU and the licensed QNX image are absent. They require a human to complete the account and license steps. Do not substitute an unlicensed image.

1. Sign into or create a myQNX account at https://www.qnx.com/account/login.html. Request the free non-commercial license via https://www.qnx.com/getqnx or https://www.qnx.com/products/everywhere/, then accept and deploy it in https://www.qnx.com/account/dashboard. Install QNX Software Center and SDP 8.0 using the [official host installation guide](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.qnxsdp.quickstart/topic/install_host.html). Install QEMU for your supported host and the `com.qnx.qnx800.quickstart.qemu` package in Software Center. Find its installed QEMU folder (commonly `~/qnx800/images/qemu`) and run the provided `unpack_qemu_image.sh` as described in the [QNX QEMU guide](https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.target_images/topic/qsti_qemu/getting_started.html).
2. In a terminal, from the repo, source the actual SDP installation and build (adjust the path for your installation):

```sh
source ~/qnx800/qnxsdp-env.sh
qcc -Vgcc_ntox86_64 -O2 -Wall -Wextra -o target/isochron-agent-qnx target/agent.c
```

3. In the unpacked QEMU runtime directory, start the image and obtain its address in a second terminal in the same directory:

```sh
mkqnximage --run
# in another terminal, same runtime directory:
mkqnximage --getip
```

If the image hasn't been built yet, follow the QEMU package's setup guide; the general utility supports `mkqnximage --type=qemu --arch=x86_64 --build`. See [mkqnximage reference](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/m/mkqnximage.html) and [qcc reference](https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/q/qcc.html). Use the actual guest IP returned above, not a guessed address.

4. From the repo, copy the binary and run it using the access configured for your image:

```sh
scp target/isochron-agent-qnx root@<GUEST_IP>:/data/isochron-agent
ssh root@<GUEST_IP> '/data/isochron-agent --scenario 0 --overload'
```

A working QNX agent prints `Isochron QNX target agent` on stderr and JSONL on stdout. Confirm `/dev/isochron` exists in a separate guest terminal. Resolve reported attach or scheduling permission errors according to the image security policy. Do not present failed priority setup as successful real-time scheduling.

5. To send actual guest data to the console, start the host in external mode from the repo:

```sh
ISOCHRON_EXTERNAL=1 ./scripts/run-demo.sh
```

In a second host terminal bridge the guest's stdout over SSH to the loopback listener (substitute the IP):

```sh
ssh root@<GUEST_IP> '/data/isochron-agent --scenario 0 --overload' | python3 -c 'import socket,sys; s=socket.create_connection(("127.0.0.1",8766)); [s.sendall(line) for line in sys.stdin.buffer]'
```

Open http://127.0.0.1:8765. In external mode, scenario and stress buttons are disabled: restart the guest command with `--scenario 0`, `1`, or `2`, and optionally `--overload`. The listener trusts the source label supplied by the sender; it is not an attestation mechanism. External scenario copy remains the default medical pack, so use scenario 0 for the demonstration until scenario metadata is added to the wire protocol. Stop the guest with Ctrl-C and the VM using `mkqnximage --stop` from the runtime directory.
