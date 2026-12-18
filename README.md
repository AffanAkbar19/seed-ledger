# The Seed Ledger — CS-110 Blockchain Simulator (Phase II)

**Course:** CS-110 Fundamentals of Computer Programming (FoCP) — NUST SEECS  
**Theme:** *The Seed Ledger* — A tamper-evident record book for heirloom seed trades  
**Custom Hash:** **MASH-32** (seeded with team CMS IDs `585981`, `592135`, `604750`)  
**Rule Twist:** **Time-Locked Transactions ("Locked Until Harvest")** — A seed trade cannot be confirmed until the blockchain reaches its harvest block height (`unlockBlock`).

### Team Members
| Name | CMS ID | Primary Responsibility |
| :--- | :---: | :--- |
| **Syed Muhammad Aliyan Ali** | `585981` | Theme, data model (`types.h`), UI menu & explorer (`main.cpp`, `storage.cpp`) |
| **Affan Akbar** | `592135` | Custom MASH-32 hash, Toy RSA signatures, Merkle root (`crypto.h/.cpp`), Genesis block |
| **Muhammad Yahya Shahzad** | `604750` | Mining, harvest time-lock twist, chain verifier, tamper demo (`chain.h/.cpp`), persistence |

> **Git Repository Link:** `https://github.com/<your-username>/the-seed-ledger` *(Replace with your team's live GitHub URL after pushing using the Git guide below.)*

---

## 1. Project Structure

Implemented in plain procedural C++ (**no classes**, **no STL containers**, **no external libraries** — only `<iostream>`, `<fstream>`, `<string>`, `<ctime>`):

```text
seed-ledger/
├── .vscode/
│   ├── tasks.json              # VS Code build task (Ctrl+Shift+B)
│   └── launch.json             # VS Code launch/debug configuration
├── screenshots/                # Test case screenshots for the report
├── types.h                     # Constants & structs (Wallet, Transaction, Block, Mempool, Blockchain, Stats)
├── crypto.h / crypto.cpp       # MASH-32 hash, Avalanche demo, Toy RSA signatures, Merkle root, Block hash
├── chain.h  / chain.cpp        # Genesis block, wallets, mempool, time-lock mining, verifier (a-f), tamper demo
├── storage.h / storage.cpp     # Human-readable file Save/Load, Chain Explorer, Statistics report
├── main.cpp                    # Interactive console menu & validated input helpers
├── README.md                   # This User Manual
├── PROJECT_REPORT.md           # Full Phase-II Project Report (Markdown)
├── PROJECT_REPORT.pdf          # Print-ready Phase-II Project Report (PDF)
└── VIVA_AND_DEMO_GUIDE.md      # 5-minute live demo script & viva Q&A
```

---

## 2. How to Compile and Run

### Option A: Windows PowerShell / Command Prompt (MinGW / MSYS2 `g++`)
```powershell
cd "C:\Users\Affan Akbar\Downloads\seed-ledger"
g++ -Wall -Wextra main.cpp crypto.cpp chain.cpp storage.cpp -o seed_ledger.exe
.\seed_ledger.exe
```

### Option B: VS Code
1. Open VS Code and click **File -> Open Folder...** -> select the `seed-ledger` folder.
2. Press **`Ctrl + Shift + B`** to build (`tasks.json` compiles all `.cpp` files into `seed_ledger.exe`).
3. Open the integrated terminal (`` Ctrl + ` ``) and run:
   ```powershell
   .\seed_ledger.exe
   ```

### Option C: Linux / macOS
```bash
g++ -Wall -Wextra main.cpp crypto.cpp chain.cpp storage.cpp -o seed_ledger
./seed_ledger
```

---

## 3. Menu Guide

When the program starts, it automatically mines **Block 0 (Genesis Block)** containing the team's names and quote (`"Nothing grows from a copied seed; everything grows from a kept one."`) and displays the main menu:

| Option | Name | What It Does |
| :---: | :--- | :--- |
| **1** | **Create Farmer Wallet** | Creates a new farmer wallet with a unique Toy RSA `(publicKey, privateKey)` pair, a `SEED-<hash>` address, and starting balance `0`. |
| **2** | **Create Seed Trade (Transaction)** | Lets you pick Sender & Receiver from a numbered list, enter seed type, amount, miner fee, and **harvest unlock block** (`0` = immediate, or future block height to lock until harvest). Validates rules, signs with sender's private key, and queues in the Mempool. Invalid trades are rejected and logged with reasons. |
| **3** | **Mine New Block (Proof-of-Work)** | Picks up to 9 **unlocked** (`unlockBlock <= nextIndex`) pending trades in **highest-fee-first** order, creates a Coinbase reward (`50 + fees`), computes the Merkle root, solves PoW (`00...`), appends the new `Block*` node, and updates balances. Locked trades remain waiting in the Mempool. |
| **4** | **Chain Explorer** | Submenu with 4 views: **(1) Block List**, **(2) Block Details**, **(3) Wallet Balances**, and **(4) Transaction History & Mempool** (shows `READY FOR HARVEST` vs `LOCKED until Block X`). |
| **5** | **Verify Entire Blockchain** | Walks the linked list with pointers from Genesis to Latest and verifies **(a)** recomputed hash, **(b)** `previousHash` link, **(c)** PoW difficulty, **(d)** Merkle root, **(e)** digital signatures + harvest time-lock, and **(f)** balance replay (no negative balances, no double-spend, no wallet tampering). |
| **6** | **Tamper & Attack Demonstration** | Deliberately launches one of 5 attacks in memory (1: Genesis message, 2: Tx amount, 3: Forged signature, 4: Broken previous-hash link, 5: Harvest time-lock violation) and runs the verifier immediately to show detection. |
| **7** | **MASH-32 Hash Avalanche Demo** | Hashes `"TRANSFER 42"` vs `"TRANSFER 43"`, prints both 8-char hex codes and 32-bit binary strings, and displays exact flipped bit count (`15 / 32 bits = 46%`). |
| **8** | **Save Ledger to File** | Saves chain config, stats, wallets, mempool, and all blocks to a readable `key=value` text file (default: `seed_ledger.txt`). |
| **9** | **Load Ledger from File** | Frees current blocks (`freeBlockchain`), loads wallets, mempool, and blocks from file, and **automatically verifies** the loaded chain (catches hand-edited tampering). |
| **10** | **View Statistics & Summary Report** | Shows chain length, blocks mined, total transactions, average mining time, hash attempts, total fees, richest farmer wallet, and rejected transactions with reasons. |
| **0** | **Exit** | Prints the final Statistics Summary Report and calls `freeBlockchain()` to `delete` all dynamically allocated `Block` nodes cleanly before exiting. |

---

## 4. Sample Session

Below is an actual recorded session demonstrating wallet creation, mining, rejected invalid trades, the **Time-Locked Until Harvest** twist, verification, and tamper detection:

```text
==============================================
       THE SEED LEDGER (CS-110 Phase 02)
   Heirloom Seed Blockchain Simulator in C++
   Twist: Time-Locked Until Harvest Cycle
==============================================
Genesis Block #0 created! Hash: 0000c73a

Enter choice: 7
===== MASH-32 AVALANCHE DEMO =====
CMS IDs mixed in: 585981, 592135, 604750

Input 1 : "TRANSFER 42"
Hex 1   : a6e43293
Bits 1  : 10100110111001000011001010010011

Input 2 : "TRANSFER 43"
Hex 2   : 85737c10
Bits 2  : 10000101011100110111110000010000

Diff    : 00100011100101110100111010000011 (1 = bit flipped)
Flipped : 15 / 32 bits (46%)
==================================

# Created 3 wallets: Syed Muhammad Aliyan Ali, Affan Akbar, Muhammad Yahya Shahzad
# Mined Block 1 by Aliyan (+50 seeds coinbase reward)
# Tested invalid trades -> Rejected:
#   TX-2: Self-transfer is not allowed
#   TX-3: Insufficient balance (available: 0, needed: 11)
# Added TX-4: Aliyan -> Affan (15 Heirloom Tomato, Fee: 2, Unlock Block: 0)
# Added TX-5: Aliyan -> Yahya (10 Heritage Wheat,  Fee: 5, Unlock Block: 3) -> LOCKED UNTIL HARVEST

Enter choice: 3   (Miner: Affan Akbar)
===== BLOCK 2 MINED! =====
  Miner        : Affan Akbar (SEED-0237e563)
  Block Hash   : 009a2c3f
  Previous Hash: 0072f41d
  Merkle Root  : 4be7ae92
  Nonce Found  : 424
  Hash Attempts: 425
  Time Taken   : 0.007 seconds
  Transactions : 2 (1 coinbase + 1 trades)
  Miner Earned : 52 seeds (50 reward + 2 fees)
  Note: 1 trade(s) stayed in Mempool (LOCKED until their harvest block).
===========================

Enter choice: 3   (Miner: Muhammad Yahya Shahzad)
===== BLOCK 3 MINED! =====
  Miner        : Muhammad Yahya Shahzad (SEED-3a778dee)
  Block Hash   : 003148ed
  Previous Hash: 009a2c3f
  Merkle Root  : b393b057
  Nonce Found  : 62
  Hash Attempts: 63
  Time Taken   : 0.001 seconds
  Transactions : 2 (1 coinbase + 1 trades)
  Miner Earned : 55 seeds (50 reward + 5 fees)
===========================

Enter choice: 5
===== VERIFYING THE SEED LEDGER =====
Checking Block 0... OK
Checking Block 1... OK
Checking Block 2... OK
Checking Block 3... OK

>>> CHAIN VERIFIED SUCCESSFULLY! All 4 block(s) are valid. <<<

Enter choice: 8 -> Saved to "seed_ledger.txt"
Enter choice: 6 -> Attack 2 (Modify TX-4 amount in Block 2 by +1000)

[Attack] Increased amount of TX-4 in Block 2 by +1000 seeds!
Running verifier now...

Checking Block 0... OK
Checking Block 1... OK
Checking Block 2... FAILED!
  [(d) Merkle Root Mismatch] Stored root is 4be7ae92, recomputed root is 9a521877.
  [(e) Invalid Signature] Transaction TX-4 signature does not match sender's public key!
  [(f) Negative Balance / Double-Spend] Wallet Syed Muhammad Aliyan Ali (SEED-0ad310f7) went to -967 on transaction TX-4.

>>> CHAIN VERIFICATION FAILED! First broken block: Block 2 <<<

Enter choice: 0
========================================
   THE SEED LEDGER - SUMMARY REPORT
========================================
Chain Length (incl. Genesis): 4 block(s)
Blocks Mined                : 3
Total Confirmed Transactions: 5
Average Mining Time         : 0.00266667 seconds
Total Hash Attempts         : 489
Total Fees Collected        : 7 seeds
Richest Farmer Wallet       : Affan Akbar (SEED-0237e563) - 67 seeds
Rejected Transactions       : 2
  - TX-2: Self-transfer is not allowed
  - TX-3: Insufficient balance (available: 0, needed: 11)
========================================
All dynamically allocated blocks freed. Goodbye!
```

---

## 5. Git Setup Guide (For Team Commit History — 10% Marks)

To make sure all three team members appear in the repository's Git commit history:

1. **Create an empty GitHub repo** named `the-seed-ledger` and invite all 3 members as collaborators.
2. **Initialize locally and commit by module:**
   ```powershell
   cd "C:\Users\Affan Akbar\Downloads\seed-ledger"
   git init
   git branch -M main
   git remote add origin https://github.com/<your-username>/the-seed-ledger.git

   # Member 1 (Syed Muhammad Aliyan Ali): data model, UI menu & explorer
   git add .gitignore .vscode types.h main.cpp
   git commit -m "Add core data structures, VS Code config, and interactive console menu"

   # Member 2 (Affan Akbar): MASH-32 hash, Toy RSA signatures & Merkle root
   git add crypto.h crypto.cpp
   git commit -m "Implement MASH-32 custom hash, Toy RSA signatures, and pairwise Merkle root"

   # Member 3 (Muhammad Yahya Shahzad): mining, time-lock twist, verifier & persistence
   git add chain.h chain.cpp storage.h storage.cpp
   git commit -m "Implement PoW mining, harvest time-lock twist, chain verifier, tamper demo, and file persistence"

   # Documentation & Report
   git add README.md PROJECT_REPORT.md PROJECT_REPORT.pdf VIVA_AND_DEMO_GUIDE.md screenshots/
   git commit -m "Add Phase-II project report, test screenshots, README, and demo guide"
   git push -u origin main
   ```
   *(Best practice: each teammate should push at least 2–3 commits from their own GitHub account so `git log` shows meaningful contributions from every member!)*
