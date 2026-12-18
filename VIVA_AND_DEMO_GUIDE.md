# The Seed Ledger — Live Demo Script & Viva Preparation Guide

This guide prepares all three team members (**Syed Muhammad Aliyan Ali**, **Affan Akbar**, and **Muhammad Yahya Shahzad**) for the **20% Live Demo + Tamper Challenge** and **20% Presentation & Viva**.

> **Remember from the rubric:** Every member must be able to explain **any** part of the project, not just their own module.

---

## Part 1: 5-Minute Live Demo Script

Run `.\seed_ledger.exe` and follow these exact steps to showcase every single requirement cleanly:

1. **Show Genesis Block & MASH-32 Avalanche (30 sec)**
   - Point out `Genesis Block #0 created! Hash: 00...` on startup.
   - Choose **`7` (MASH-32 Avalanche Demo)** -> show `"TRANSFER 42"` vs `"TRANSFER 43"` flipping **15 / 32 bits (46%)** with CMS IDs `585981, 592135, 604750`.
   - Choose **`4` -> `2` -> `0`** (Explorer -> Block Details -> Block 0) to show your team names and quote stored inside Genesis.

2. **Create Farmer Wallets & Mine Block 1 (45 sec)**
   - Choose **`1`** three times to create: `Aliyan`, `Affan`, `Yahya`. Point out each wallet's unique `SEED-...` address, `publicKey`, and `privateKey`.
   - Choose **`3` (Mine Block)** -> select **`1` (Aliyan)**. Show PoW nonce, hash attempts, time taken, and `+50` seed Coinbase reward.

3. **Validation, Rejections & Time-Lock Harvest Twist (1 min)**
   - Choose **`2`** -> try a self-transfer (`Aliyan -> Aliyan`) -> **Rejected** and logged.
   - Choose **`2`** -> create an immediate trade: `Aliyan -> Affan`, `Heirloom Tomato`, amount `15`, fee `2`, harvest block `0`.
   - Choose **`2`** -> create a **Time-Locked** trade: `Aliyan -> Yahya`, `Heritage Wheat`, amount `10`, fee **`5`** (higher fee!), harvest block **`3`**.
   - Choose **`3` (Mine Block 2)** by `Affan` -> highlight the output:
     - Even though `Heritage Wheat` paid a **higher fee (`5 > 2`)**, it **stayed locked in the Mempool** because Block 2 < Harvest Block 3!
   - Choose **`3` (Mine Block 3)** by `Yahya` -> now Block 3 >= Harvest Block 3, so `Heritage Wheat` unlocks and confirms!

4. **Chain Verification & Save to File (30 sec)**
   - Choose **`5` (Verify Entire Blockchain)** -> all 4 blocks print `OK` and `CHAIN VERIFIED SUCCESSFULLY!`.
   - Choose **`8` (Save Ledger)** -> press Enter to save to `seed_ledger.txt`.

5. **In-Memory Tamper Demo + Instructor File Tamper Challenge (1.5 min)**
   - Choose **`6` (Tamper Demo)** -> pick Attack `2` on Block `2` -> show verifier catching `(d) Merkle Root Mismatch`, `(e) Invalid Signature`, and `(f) Negative Balance`.
   - Choose **`9` (Load Ledger)** -> reload clean `seed_ledger.txt` -> chain verifies `OK` again!
   - **Invite the instructor** to open `seed_ledger.txt` in Notepad and edit ANY value (amount, seed type, signature, balance, previousHash, nonce, unlockBlock, or 1 letter of Genesis).
   - Press **`9` (Load Ledger)** -> program loads the modified file and immediately prints the exact broken block and every failed check!

6. **Statistics & Memory Cleanup (15 sec)**
   - Choose **`0` (Exit)** -> displays the full Summary Report (blocks mined, total txs, average mining time, hash attempts, richest farmer, total fees, rejected txs) and confirms `All dynamically allocated blocks freed.`

---

## Part 2: Quick Viva Q&A (Every Member Must Know These!)

### Q1. Why are there no `class` definitions or `std::vector` in your code?
- The CS-110 project specification explicitly requires procedural C++ with `struct`s, arrays, pointers, and **no classes** or external libraries. Using fixed-size arrays (`MAX_WALLETS`, `MAX_TX_PER_BLOCK`, `MAX_MEMPOOL`) and a pointer-linked chain of `Block*` structs keeps memory layout simple and transparent.

### Q2. How are blocks linked in memory, and how do you avoid memory leaks?
- Every block is dynamically allocated on the heap with `new Block` (in `initBlockchain`, `mineBlock`, and `loadLedger`) and linked using a `Block* next` pointer inside `struct Block`.
- `struct Blockchain` stores `Block* genesis` (head) and `Block* latest` (tail).
- Before exiting (Option `0`) and before reloading a file (Option `9`), `freeBlockchain()` walks from `genesis` to `nullptr`, saves `curr->next`, and calls `delete curr` on every single block.

### Q3. How does your custom MASH-32 hash work?
- Located in `crypto.cpp` (`mash32Number` and `mash32`).
- It starts from an initial 32-bit state combined from all three team CMS IDs (`585981`, `592135`, `604750`).
- For every character in the input string, it XORs with `ch + CMS_ALIYAN`, multiplies by `CMS_AFFAN | 1` (forced odd so multiplication is invertible mod $2^{32}$ and doesn't zero out bits), rotates left by 7 bits, and adds `CMS_YAHYA + index`.
- Finally, 3 avalanche rounds XOR shifted bits and multiply by odd CMS constants so changing 1 letter flips roughly 50% of the 32 bits (`"TRANSFER 42"` vs `"TRANSFER 43"` flips 15/32 bits = 46%).

### Q4. How do your Toy Digital Signatures work without reusing the private key during verification?
- We use a simplified **Mini-RSA** scheme in `crypto.cpp` with two small primes $p = 251, q = 257$, giving $n = 64507$ and $\phi(n) = 64000$.
- Since $64000 = 2^9 \times 5^3$, any `privateKey` $d$ not divisible by 2 or 5 is guaranteed to be coprime to $\phi(n)$. A simple `for` loop finds `publicKey` $e$ such that $(e \cdot d) \bmod 64000 = 1$.
- **Signing:** `sig = modPow(mash32Number(txData) % 64507, privateKey, 64507)`.
- **Verifying:** `recovered = modPow(sig, publicKey, 64507)` and checks `recovered == mash32Number(txData) % 64507`. Only `publicKey` is used during verification!
- `modPow` uses `unsigned long long` internally so `64507 * 64507` (~4.16 billion) never overflows.

### Q5. How does your Merkle Root handle an odd number of transactions?
- In `calculateMerkleRoot()` (`crypto.cpp`), we hash all transactions into a string array `level[]`.
- At each tree level, if the count `n` is odd (`n % 2 == 1`), we **duplicate the last hash** (`level[n] = level[n - 1]; n++;`), matching Bitcoin's Merkle tree rule.
- Then we hash adjacent pairs `mash32(level[i] + level[i + 1])` until `n == 1`. If a block has 0 transactions (Genesis), it returns `mash32("EMPTY_BLOCK")`.

### Q6. Explain your Consensus / Rule Twist ("Time-Locked Until Harvest").
- Every `Transaction` has an integer field `unlockBlock` representing the harvest cycle block height.
- During **mining (`mineBlock`)**, the miner only considers mempool transactions where `tx.unlockBlock <= nextIndex`, selecting from those by **highest fee first**. Any trade with `unlockBlock > nextIndex` stays safely in the mempool until the chain reaches its harvest block.
- During **verification (`verifyChain`)**, the verifier rejects any block `i` containing a transaction with `tx.unlockBlock > i` (`[Time-Lock Violation]`). Because `unlockBlock` is also included inside `transactionDataString()`, tampering with it also breaks the digital signature and Merkle root.

### Q7. What happens if the instructor edits `seed_ledger.txt` by hand?
- `loadLedger()` reads the raw `key=value` fields straight from disk without silently recalculating hashes or balances, rebuilds the pointer-linked chain, and immediately runs `verifyChain()`.
- Depending on what the instructor edited, `verifyChain()` catches and reports the exact block and reason:
  - Edited **Genesis message** -> Block 0 `(a) Hash Mismatch`.
  - Edited **transaction amount / seedType / receiver** -> `(d) Merkle Root Mismatch`, `(e) Invalid Signature`, and possibly `(f) Negative Balance`.
  - Edited **signature** -> `(d) Merkle Root Mismatch` and `(e) Invalid Signature`.
  - Edited **previousHash** -> `(b) Link Error` and `(a) Hash Mismatch`.
  - Edited **nonce** -> `(a) Hash Mismatch` (and if hash also edited without mining, `(c) PoW Error`).
  - Edited **coinbase amount** -> `(d) Merkle Root Mismatch` and `(f) Coinbase Tamper`.
  - Edited **wallet balance** -> `Wallet balance tampered (stored vs ledger replay)`.
  - Duplicated **transaction ID** -> `(f) Double-Spend`.
  - Edited **unlockBlock** > block index -> `[Time-Lock Violation]`.
