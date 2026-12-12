# Inconfidentes CTF

**Categories:** Web Exploitation + Reverse Engineering
**Flag format:** `flag{...}` (32 hex characters inside the braces)

> *Lisbon, 1789. The Royal Council is meeting in secret. You have intercepted the transmission.*

## Objective

Solve two stages, in order:

1. **Web Exploitation:** explore the web challenge.
2. **Reverse Engineering:** analyze the `ctf` program, decrypt the Royal Council conversation and recover the flag.

Detailed instructions for both stages are in the [`instructions/`](instructions/) directory. Start there.

## Requirements

- Linux or Termux, with a terminal that supports ANSI escape sequences
- GCC (or Clang)
- Python and pip
- No external C libraries

## Setup

```bash
cd src
gcc ctf.c -o ctf
```

## How to Play

Run all commands from inside `src/`: the program looks for its files in the current directory.

**1. Start the program**

```bash
./ctf
```

**2. Enter the passkey.** Without it, access is denied.

**3. Read the intercepted transmission.** The messages appear encrypted, in hexadecimal.

**4. Enter the decryption key** as 32 hex characters (16 bytes). A new random key is generated on every run.

**5. Recover the flag.** After the meeting ends, the program records it in a local state file. The flag is not printed.

**6. Submit your flag**

```bash
./ctf 'flag{your_flag_here}'
```

Each complete run generates a **new flag**, replacing the previous one.

## Rules

- Solve the challenge by analyzing the program. Reading the source code spoils it.
- Any debugger, disassembler or tracing tool is allowed.

## Suggested Tools

`gdb`, `objdump`, `strings`, `ltrace`, `strace`, Ghidra, or any disassembler you prefer.

## Historical Context

The Inconfidência Mineira was an independence movement that emerged in 1789 in the captaincy of Minas Gerais, Brazil, under Portuguese colonial rule. Driven by heavy taxation, economic oppression and dissatisfaction with the Crown, a group of intellectuals, military officers and local elites plotted to establish an independent republic. Its best-known member was Joaquim José da Silva Xavier, **Tiradentes**, who became the movement's symbol. The conspiracy was discovered by the authorities, leading to arrests and severe punishments.

Good luck!

