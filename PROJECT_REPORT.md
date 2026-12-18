# CS-110: Fundamentals of Computer Programming — Semester Project Report (Phase II)

**Institution:** National University of Sciences & Technology (NUST) — School of Electrical Engineering and Computer Science (SEECS), Faculty of Computing  
**Project Title:** **The Seed Ledger** — A Procedural C++ Heirloom Seed Blockchain Simulator  
**Date:** December 2026  

| Team Member | CMS ID | Role |
| :--- | :---: | :--- |
| **Syed Muhammad Aliyan Ali** | `585981` | Theme, Data Model (`types.h`), Console UI & Chain Explorer (`main.cpp`, `storage.cpp`) |
| **Affan Akbar** | `592135` | Custom Hash (`MASH-32`), Toy RSA Signatures, Merkle Root (`crypto.h/.cpp`), Genesis Block |
| **Muhammad Yahya Shahzad** | `604750` | PoW Mining, Harvest Time-Lock Twist, Chain Verifier, Tamper Demo (`chain.h/.cpp`), Persistence |

---

## 1. Chain Identity & Rationale

Every team in CS-110 registers a unique four-part **Chain Identity**. Our identity was carried directly from our Phase-I presentation into our Phase-II C++ implementation:

| Identity Part | Our Choice | Reason & Design Rationale |
| :--- | :--- | :--- |
| **1. Theme** | **The Seed Ledger** | Heirloom seeds pass from farmer to farmer across seasons, and once provenance is lost, nobody can prove where a seed came from. Recording every trade (sender, receiver, seed variety, packet quantity, timestamp, and harvest lock) on a linked blockchain makes the lineage publicly verifiable without relying on a central broker. |
| **2. Custom Hash Design** | **MASH-32** (32-bit custom hash) | Built from scratch with no external libraries (`std::hash` and OpenSSL excluded). Every mixing round injects our three CMS IDs (`585981`, `592135`, `604750`) using XOR, odd-constant multiplication, 7-bit left rotation, and 3 final avalanche rounds. Produces an 8-character hexadecimal fingerprint where flipping 1 input character flips ~45–50% of the output bits. |
| **3. Genesis Block (Block 0)** | Team name, member names & motto | Block 0 has `previousHash = "NONE"` and embeds: `"The Seed Ledger \| Syed Muhammad Aliyan Ali, Affan Akbar, Muhammad Yahya Shahzad \| Nothing grows from a copied seed; everything grows from a kept one."` Because `genesisData` is hashed directly into Block 0's `hash`, editing even one character invalidates Block 0 and breaks every subsequent `previousHash` link. |
| **4. Consensus / Rule Twist** | **Time-Locked Transactions ("Locked Until Harvest")** | Real heirloom seed exchanges happen on seasonal harvest cycles — a farmer can agree to a trade early, but seeds cannot be delivered before harvest. Each transaction carries an `unlockBlock` field. Even if a locked trade offers a higher miner fee, the miner leaves it waiting in the Mempool until `block.index >= tx.unlockBlock`, and the chain verifier strictly rejects any block containing a prematurely confirmed transaction. |

---

## 2. Data Structures & Pointer Architecture

In strict compliance with the CS-110 specification (**no classes**, **no STL containers**, **no external libraries**), the simulator uses six plain `struct` types in `types.h`, fixed-size arrays, and a singly linked list of dynamically allocated `Block` nodes.

### 2.1 Core Structures (`types.h`)

| Struct | Key Fields | Purpose |
| :--- | :--- | :--- |
| `Wallet` | `ownerName`, `address`, `publicKey`, `privateKey`, `balance` | Represents a farmer's account. `address` is `"SEED-" + mash32(ownerName \| publicKey)`. Balances start at `0` and grow via mining rewards or incoming trades. |
| `Transaction` | `id`, `sender`, `receiver`, `seedType`, `amount`, `fee`, `timestamp`, `unlockBlock`, `signature`, `status` | Represents one heirloom seed trade or a `COINBASE` mining reward. `unlockBlock` enforces the harvest cycle twist. |
| `Block` | `index`, `timestamp`, `previousHash`, `merkleRoot`, `nonce`, `difficulty`, `genesisData`, `transactions[10]`, `txCount`, `hash`, **`Block* next`** | Dynamically allocated (`new Block`) node in the linked chain. Stores up to 10 transactions and links forward via `next`. |
| `Mempool` | `transactions[50]`, `count` | Waiting room holding validated, signed pending trades before they are mined. |
| `Blockchain` | **`Block* genesis`**, **`Block* latest`**, `length`, `difficulty`, `miningReward` | Holds head/tail pointers to the linked list plus chain parameters (`difficulty = 2`, `miningReward = 50`). |
| `Stats` | `blocksMined`, `totalTransactions`, `totalMiningTime`, `totalHashAttempts`, `totalFeesCollected`, `rejectedIds[100]`, `rejectedReasons[100]`, `rejectedCount` | Tracks live session metrics and rejected transaction reasons for the final summary report. |

### 2.2 Dynamic Memory & Pointer Safety
- **Allocation:** `initBlockchain()` allocates Block 0 with `new Block`; `mineBlock()` allocates each new block with `new Block` and links `chain.latest->next = newBlock; chain.latest = newBlock;`; `loadLedger()` allocates every loaded block dynamically.
- **Traversal:** `verifyChain()`, `getBlockByIndex()`, `showBlockList()`, `showTransactionHistory()`, and `saveLedger()` walk the chain exclusively via `Block* curr = chain.genesis; while (curr != nullptr) { ... curr = curr->next; }`.
- **Deallocation (Zero Leaks):** `freeBlockchain()` iterates through every node, stores `Block* nextBlock = curr->next`, and calls `delete curr` before program exit (`Option 0`) and before reloading any file (`Option 9`).

---

## 3. Complete Function Reference

### 3.1 Cryptography Module (`crypto.h` / `crypto.cpp`)
| Function | Description |
| :--- | :--- |
| `mash32Number(input)` | Core 32-bit custom hash seeded and mixed with CMS IDs `585981`, `592135`, `604750`. |
| `mash32(input)` | Converts the 32-bit `mash32Number` output into an 8-character lowercase hex string. |
| `runAvalancheDemo()` | Hashes `"TRANSFER 42"` vs `"TRANSFER 43"`, prints hex & 32-bit binary views, and counts flipped bits. |
| `modPow(base, exp, mod)` | Iterative fast modular exponentiation using `unsigned long long` to avoid 32-bit overflow. |
| `generateKeyPair(name, num, pub, priv)` | Generates a Mini-RSA key pair (`n = 64507`, `phi = 64000`, `p = 251`, `q = 257`) with `priv != pub`. |
| `deriveAddress(pubKey, ownerName)` | Builds a readable farmer address (`SEED-<8 hex chars>`). |
| `transactionDataString(tx)` | Serializes all signable transaction fields (including `unlockBlock`) into a canonical pipe-separated string. |
| `signTransaction(tx, privKey)` | Computes `modPow(mash32Number(txData) % 64507, privKey, 64507)` using sender's private key. |
| `verifyTransactionSignature(tx, pubKey)` | Recovers hash with `modPow(sig, pubKey, 64507)` using **only** sender's public key and compares. |
| `hashTransaction(tx)` | Returns `mash32(transactionDataString(tx) + "|" + tx.signature)`. |
| `calculateMerkleRoot(txs, count)` | Pairwise hashes transaction hashes using arrays; duplicates the last hash whenever a level has an odd count; returns `mash32("EMPTY_BLOCK")` if `count == 0`. |
| `calculateBlockHash(b)` | Hashes `index \| timestamp \| previousHash \| merkleRoot \| nonce \| difficulty \| genesisData`. |
| `meetsDifficulty(hash, difficulty)` | Returns `true` if `hash` begins with `difficulty` leading `'0'` hex characters. |

### 3.2 Blockchain & Consensus Module (`chain.h` / `chain.cpp`)
| Function | Description |
| :--- | :--- |
| `initBlockchain(chain, mempool, stats)` | Initializes parameters, zeroes stats, allocates and mines Block 0 (Genesis). |
| `freeBlockchain(chain)` | Frees every dynamically allocated `Block` via `delete` and resets pointers to `nullptr`. |
| `findWalletByAddress` / `findWalletByName` | Linearly searches `wallets[]` by address or owner name. |
| `createWallet(wallets, count, name)` | Validates uniqueness/capacity, generates keys & address, initializes balance to `0`. |
| `getPendingOutgoing(mempool, addr)` | Computes sum of `amount + fee` of pending trades from `addr` to prevent mempool double-spending. |
| `logRejectedTx(stats, txId, reason)` | Appends rejected transaction ID and human-readable reason to `Stats`. |
| `createTransaction(...)` | Validates positive amount, non-negative fee/unlockBlock, existing wallets, no self-transfer, and sufficient available balance; signs and adds to `Mempool`. |
| `mineBlock(...)` | Selects up to 9 unlocked trades (`unlockBlock <= nextIndex`) by **highest fee first**, adds `COINBASE` reward (`50 + fees`), computes Merkle root, solves Proof-of-Work, links new `Block*`, updates balances & stats. |
| `verifyChain(chain, wallets, count)` | Walks pointer chain checking **(a)** recomputed hash, **(b)** `previousHash` link, **(c)** PoW, **(d)** Merkle root, **(e)** signatures + harvest time-lock, **(f)** balance replay (no negative balance / no double-spend / coinbase integrity / wallet balance match). |
| `getBlockByIndex(chain, index)` | Traverses `next` pointers to locate Block `#index`. |
| `runTamperDemo(chain, wallets, count)` | Interactive menu of 5 deliberate attacks (Genesis edit, amount tamper, forged signature, broken link, time-lock violation) followed by immediate verification. |

### 3.3 Persistence, Explorer & UI (`storage.h/.cpp`, `main.cpp`)
| Function | Description |
| :--- | :--- |
| `saveLedger(...)` | Writes config, stats, wallets, mempool, and all blocks in a human-readable `key=value` text file. |
| `loadLedger(...)` | Frees existing chain, parses saved text safely (handles spaces & Windows CRLF), rebuilds linked blocks with `new Block`, and runs `verifyChain()` immediately. |
| `showBlockList` / `showBlockDetails` | Chain Explorer views for full block table and single-block inspection. |
| `showWallets` / `showTransactionHistory` | Displays farmer wallets (with pending outgoing amounts), confirmed history, and mempool lock states. |
| `showStatisticsReport(...)` | Prints final session report (blocks mined, total txs, avg mining time, hash attempts, richest farmer, total fees, rejected txs). |
| `readInt` / `readText` / `pickWalletAddress` | Validated console input helpers in `main.cpp` preventing infinite input loops. |
| `runExplorerMenu` / `main` | Interactive console menus driving the full simulator lifecycle. |

---

## 4. Flow Diagram: Lifecycle of a Transaction (Creation to Confirmation)

```mermaid
flowchart TD
    A["1. Farmer Enters Trade<br/>(Sender, Receiver, Seed Type, Amount, Fee, Harvest Unlock Block)"] --> B{"2. Validate Rules<br/>Amount > 0, Fee >= 0, Wallets Exist,<br/>No Self-Transfer, Available Balance >= Amt + Fee"}
    B -- "Invalid" --> R["Log to Rejected List<br/>(Stats Report) & Reject"]
    B -- "Valid" --> C["3. Digital Signature (Mini-RSA)<br/>sig = modPow(MASH32(txData) % 64507, sender.privateKey, 64507)"]
    C --> D["4. Enter Mempool<br/>Status = 'pending'"]
    D --> E["5. Miner Starts New Block #N"]
    E --> F{"6. Harvest Time-Lock Check<br/>unlockBlock <= N ?"}
    F -- "No (Locked Until Harvest)" --> D
    F -- "Yes (Unlocked)" --> G["7. Priority Selection<br/>Pick Highest-Fee Unlocked Trades (max 9)"]
    G --> H["8. Verify Signature with Public Key<br/>Add Coinbase Reward (50 + Total Fees)"]
    H --> I["9. Compute Pairwise Merkle Root<br/>(Duplicate last hash if odd count)"]
    I --> J["10. Proof-of-Work Mining<br/>Increment Nonce until MASH32(header) starts with '00'"]
    J --> K["11. Link New Block* onto Chain<br/>Update Balances & Set Status = 'confirmed'"]
    K --> L["12. Chain Verification (a)-(f)<br/>Any Tampering Caught with Exact Block & Reason"]
```

---

## 5. Custom Hash Function (MASH-32) Design & Avalanche Analysis

### 5.1 Algorithm Design (`crypto.cpp`)
**MASH-32** takes any string and produces a deterministic 32-bit unsigned integer formatted as 8 lowercase hexadecimal characters:

1. **CMS-Seeded Initialization:**
   ```cpp
   unsigned int h = CMS_ALIYAN ^ (CMS_AFFAN << 5) ^ (CMS_YAHYA << 11);
   // CMS_ALIYAN = 585981, CMS_AFFAN = 592135, CMS_YAHYA = 604750
   ```
2. **Per-Character Mixing Loop:** For each byte `ch` at index `i`:
   - XOR with `ch + CMS_ALIYAN`
   - Multiply by `(CMS_AFFAN | 1u)` — forcing the multiplier to be odd guarantees it is invertible modulo $2^{32}$ so upper and lower bits mix without collapsing to zero
   - Circular rotate left by 7 bits: `(h << 7) | (h >> 25)`
   - Add `CMS_YAHYA + i` so character order matters (e.g., `"AB"` differs completely from `"BA"`)
3. **Final Avalanche Diffusion (3 Rounds):**
   - Each round XORs `h >> 16`, multiplies by `(CMS_ALIYAN | 1u)`, XORs `h >> 13`, multiplies by `(CMS_YAHYA | 1u)`, and XORs `h >> 16`. This spreads any 1-bit input difference across all 32 output bits.

### 5.2 Measured Avalanche Examples (Real Program Outputs)

| Input A | MASH-32 (A) | Input B (1-Char Change) | MASH-32 (B) | Bits Flipped | Avalanche % |
| :--- | :---: | :--- | :---: | :---: | :---: |
| `"TRANSFER 42"` | `a6e43293` | `"TRANSFER 43"` | `85737c10` | **15 / 32** | **46%** |
| `"Heirloom Tomato"` | `9e854e97` | `"Heirloom tomato"` | `d207f0e3` | **15 / 32** | **46%** |
| `"Block 1: 50 seeds"` | `3f370baf` | `"Block 1: 51 seeds"` | `3427ce24` | **12 / 32** | **37%** |
| `"The Seed Ledger"` | `c4b6d33f` | `"The Seed Ledger."` | `a1810179` | **16 / 32** | **50%** |

Across these four single-character mutation tests, MASH-32 averages **14.5 / 32 flipped bits (45.3%)**, closely matching the ideal 50% cryptographic avalanche criterion.

---

## 6. Test Cases & Verification Screenshots

All test cases below were executed directly on `seed_ledger.exe` compiled with `g++ -Wall -Wextra` (zero warnings, zero errors).

### TC-01: MASH-32 Avalanche Demonstration
- **Objective:** Confirm deterministic hashing and strong avalanche effect when 1 character changes (`"TRANSFER 42"` vs `"TRANSFER 43"`).
- **Result:** PASS — 15 of 32 bits flipped (**46%**).

![TC-01 MASH-32 Avalanche Demo](screenshots/tc01_avalanche.png)

### TC-02: Valid Chain, Time-Locked Harvest Twist & Full Verification
- **Setup:** Created 3 wallets (`Syed Muhammad Aliyan Ali`, `Affan Akbar`, `Muhammad Yahya Shahzad`), mined Block 1 for Aliyan (`+50` seeds), submitted `TX-4` (Heirloom Tomato, fee `2`, `unlockBlock = 0`) and `TX-5` (Heritage Wheat, higher fee `5`, `unlockBlock = 3`).
- **Result:** PASS — When Block 2 was mined, `TX-5` **stayed locked in the Mempool** despite its higher fee because Block 2 < Harvest Block 3. When Block 3 was mined, `TX-5` automatically unlocked and confirmed (`50 + 5 = 55` seeds to Yahya). Full chain verification passed all 4 blocks.

![TC-02 Valid Chain and Time-Lock](screenshots/tc02_valid_chain_and_timelock.png)

### TC-03: Chain Explorer, Rejected Transactions & Statistics Summary Report
- **Setup:** Attempted a self-transfer (`TX-2`) and an insufficient-balance trade (`TX-3`), inspected Chain Explorer views, and exited cleanly.
- **Result:** PASS — Invalid trades were rejected and logged with exact reasons; Explorer showed accurate balances (`Aliyan: 18`, `Affan: 67`, `Yahya: 65`); Exit printed the complete Summary Report and freed all dynamic memory.

![TC-03 Explorer and Statistics Report](screenshots/tc03_explorer_and_stats.png)

### TC-04: Tamper Attack 1 — Modifying Genesis Block Message (Block 0)
- **Attack:** Appended `" [HACKED]"` to `genesisData` in Block 0.
- **Result:** CAUGHT AT BLOCK 0 — `(a) Hash Mismatch` detected immediately (`stored: 0000c73a` vs `recomputed: cf19632c`).

![TC-04 Tamper Genesis Block](screenshots/tc04_tamper_genesis.png)

### TC-05: Tamper Attack 2 — Modifying Transaction Amount in Block 2
- **Attack:** Increased `TX-4` amount in Block 2 by `+1000` seeds.
- **Result:** CAUGHT AT BLOCK 2 — Verifier flagged `(d) Merkle Root Mismatch`, `(e) Invalid Signature`, and `(f) Negative Balance / Double-Spend` (`-967` seeds).

![TC-05 Tamper Transaction Amount](screenshots/tc05_tamper_amount.png)

### TC-06: Tamper Attack 3 — Forging a Transaction Digital Signature
- **Attack:** Replaced `TX-4`'s Mini-RSA signature in Block 2 with fake value `99999`.
- **Result:** CAUGHT AT BLOCK 2 — Verifier flagged `(d) Merkle Root Mismatch` and `(e) Invalid Signature`.

![TC-06 Tamper Signature](screenshots/tc06_tamper_signature.png)

### TC-07: Tamper Attack 4 — Breaking Previous-Hash Link on Block 2
- **Attack:** Overwrote Block 2's `previousHash` with `deadbeef`.
- **Result:** CAUGHT AT BLOCK 2 — Verifier flagged `(b) Link Error` (`deadbeef` != Block 1 hash `0072f41d`) and `(a) Hash Mismatch`.

![TC-07 Tamper Previous Hash Link](screenshots/tc07_tamper_link.png)

### TC-08: Tamper Attack 5 — Violating Harvest Time-Lock Rule
- **Attack:** Altered `TX-4`'s `unlockBlock` in Block 2 to Block `12` (after Block 2).
- **Result:** CAUGHT AT BLOCK 2 — Verifier flagged `(d) Merkle Root Mismatch`, `[Time-Lock Violation]`, and `(e) Invalid Signature`.

![TC-08 Tamper Time-Lock](screenshots/tc08_tamper_timelock.png)

### TC-09: Instructor Hand-Edited Save File Tamper Challenge
- **Setup:** Saved the verified ledger to `seed_ledger.txt`, manually edited `amount=15` -> `amount=99` in the saved file on disk, and loaded the file via Option `9`.
- **Result:** CAUGHT AT BLOCK 2 ON LOAD — Verifier immediately detected `(d) Merkle Root Mismatch`, `(e) Invalid Signature`, and `(f) Negative Balance / Double-Spend` (`-51` seeds).

![TC-09 Hand-Edited File Tamper Challenge](screenshots/tc09_file_tamper_challenge.png)

---

## 7. Challenges Faced & How We Solved Them

1. **Asymmetric Signatures Without External Crypto Libraries:** Standard RSA requires large-integer libraries and the Extended Euclidean Algorithm. We solved this cleanly with a Mini-RSA modulus $n = 251 \times 257 = 64507$ ($\phi = 64000 = 2^9 \cdot 5^3$). Checking `priv % 2 != 0 && priv % 5 != 0` guarantees coprimality, a simple `for` loop finds `publicKey`, and `unsigned long long` inside `modPow()` completely eliminates multiplication overflow.
2. **Preventing Double-Spends Across Pending Mempool Transactions:** Checking only `wallet.balance` allowed a farmer to queue two pending transactions spending the same seeds. Adding `getPendingOutgoing()` subtracts pending outgoing `amount + fee` from available balance before accepting a new trade.
3. **Handling Odd Transaction Counts in Merkle Trees:** With fixed-size arrays (`MAX_TX_PER_BLOCK = 10`), odd counts could overflow if not sized properly. Allocating `level[MAX_TX_PER_BLOCK + 1]` and duplicating `level[n - 1]` when `n % 2 == 1` keeps array bounds 100% safe.
4. **Crash-Proof File Loading for the Instructor Tamper Challenge:** If an instructor hand-edits `seed_ledger.txt` on Windows Notepad (adding `\r\n` endings or non-numeric characters in a signature/number field), standard `stoi()` throws uncaught exceptions. Writing custom `readFieldValue()`, `safeToLongLong()`, and `parseUnsignedInt()` helpers ensures malformed tampered files load safely and are reported cleanly by `verifyChain()`.
5. **Preventing Pointer Memory Leaks on File Reload:** Calling `loadLedger()` repeatedly without freeing the old chain would leak every previous `Block` node. Calling `freeBlockchain(chain)` at the start of `loadLedger()` and before exiting ensures every `new Block` has a matching `delete`.

---

## 8. Team Member Contribution Table

| Team Member | CMS ID | Modules & Deliverables Owned | Contribution % |
| :--- | :---: | :--- | :---: |
| **Syed Muhammad Aliyan Ali** | `585981` | Chain theme & user workflow, core `struct` design (`types.h`), interactive console menu & input validation (`main.cpp`), Chain Explorer views (`storage.cpp`), README & User Manual | **33.3%** |
| **Affan Akbar** | `592135` | Custom **MASH-32** hash design & CMS constant mixing, Avalanche demo, Mini-RSA key generation & sign/verify, pairwise Merkle root (`crypto.h`, `crypto.cpp`), Genesis block identity, Report hash & architecture sections | **33.3%** |
| **Muhammad Yahya Shahzad** | `604750` | Mempool validation & highest-fee selection, **Time-Locked Until Harvest** twist, Proof-of-Work mining, full pointer verifier `(a)-(f)`, Tamper Demo (`chain.h`, `chain.cpp`), file persistence (`saveLedger`/`loadLedger`), test case execution & live demo prep | **33.3%** |
