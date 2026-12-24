# Why Sparkplug?

For my HomeLabs, I was exploring Wake-on-LAN capability to wake up a Custom built PC (running ubuntu/windows). Idea was to wake it up, do some heavy computation (local models or image processing) and shutdown safely. It is a critical step on my homelab setup to conserve energy for all my future goals.
 
Even for KVM over IP use-cases, a reliable WOL is a necessity.

When I started diving in, it turned out to be a black hole of endless issues.

Based on my personal "exhausting" troubleshooting experience with the ASUS AM5 board (custom configuration) and Linux, here is why standard Wake-on-LAN (WoL) is fundamentally unreliable and pushed me to towards a hardware solution:

## My experience

*   **OS Dependency**: WoL would fail because the Linux driver and ASUS BIOS could not agree on power states during shutdown. It consistently went to D3Cold state, even when some of the scripts asked not to. If the OS does not perfectly arm the hardware, the feature fails completely. To my surprise, Windows drivers worked well.

*   **Blind Operation**: When WoL failed, there was zero feedback or error messaging. The Magic Packet is a strictly one-way signal, making remote diagnosis impossible.


## General limitations

*   **No Crash Recovery**: WoL can only wake a system from a clean shutdown. It is useless if the operating system is frozen or hung.

*   **Fragile Prerequisites**: It requires a specific chain of BIOS settings (ErP, Native Power Management) and driver configurations. These are easily reset or broken by firmware updates and dual-boot conflicts.


## Hence, a hardware relay

*   **OS Independence**: It physically triggers the motherboard power headers, bypassing drivers, BIOS tables, and kernel versions entirely.

*   **State Verification**: Unlike WoL, it can actively verify if the machine is actually on or off (via ping or a power-sense pin) before attempting an action.

*   **Force Reset**: It can simulate a long-press on the power button to hard power-off a frozen machine—something software-based methods simply cannot do.
