#include "chain.h"
#include "crypto.h"
#include <iostream>
#include <ctime>

// Initialize a fresh Seed Ledger with Block 0 (Genesis Block)
void initBlockchain(Blockchain &chain, Mempool &mempool, Stats &stats) {
    chain.genesis      = nullptr;
    chain.latest       = nullptr;
    chain.length       = 0;
    chain.difficulty   = 2;   // 2 leading hex zeros ("00...")
    chain.miningReward = 50;  // 50 heirloom seed packets per mined block

    mempool.count = 0;

    stats.blocksMined        = 0;
    stats.totalTransactions  = 0;
    stats.totalMiningTime    = 0.0;
    stats.totalHashAttempts  = 0;
    stats.totalFeesCollected = 0;
    stats.rejectedCount      = 0;

    // Dynamically allocate Block 0 (Genesis Block)
    Block* g = new Block;
    g->index        = 0;
    g->timestamp    = (long long)time(0);
    g->previousHash = "NONE";
    g->difficulty   = chain.difficulty;
    g->genesisData  = "The Seed Ledger | Syed Muhammad Aliyan Ali, Affan Akbar, Muhammad Yahya Shahzad | "
                      "Nothing grows from a copied seed; everything grows from a kept one.";
    g->txCount      = 0;
    g->merkleRoot   = calculateMerkleRoot(g->transactions, 0);
    g->nonce        = 0;
    g->next         = nullptr;

    // Mine Block 0 so even Genesis satisfies Proof-of-Work
    while (true) {
        g->hash = calculateBlockHash(*g);
        if (meetsDifficulty(g->hash, g->difficulty)) {
            break;
        }
        g->nonce++;
    }

    chain.genesis = g;
    chain.latest  = g;
    chain.length  = 1;
}

// Free every dynamically allocated block in the linked list before exit or reload
void freeBlockchain(Blockchain &chain) {
    Block* curr = chain.genesis;
    while (curr != nullptr) {
        Block* nextBlock = curr->next;
        delete curr;
        curr = nextBlock;
    }
    chain.genesis = nullptr;
    chain.latest  = nullptr;
    chain.length  = 0;
}

int findWalletByAddress(Wallet wallets[], int walletCount, string address) {
    for (int i = 0; i < walletCount; i++) {
        if (wallets[i].address == address) {
            return i;
        }
    }
    return -1;
}

int findWalletByName(Wallet wallets[], int walletCount, string ownerName) {
    for (int i = 0; i < walletCount; i++) {
        if (wallets[i].ownerName == ownerName) {
            return i;
        }
    }
    return -1;
}

// Create a new farmer wallet with a toy RSA key pair and starting balance 0
bool createWallet(Wallet wallets[], int &walletCount, string ownerName) {
    if (walletCount >= MAX_WALLETS) {
        cout << "Error: Maximum wallet limit (" << MAX_WALLETS << ") reached.\n";
        return false;
    }
    if (ownerName.length() == 0) {
        cout << "Error: Farmer name cannot be empty.\n";
        return false;
    }
    if (findWalletByName(wallets, walletCount, ownerName) != -1) {
        cout << "Error: A farmer wallet with that name already exists.\n";
        return false;
    }

    Wallet w;
    w.ownerName = ownerName;
    generateKeyPair(ownerName, walletCount + 1, w.publicKey, w.privateKey);
    w.address = deriveAddress(w.publicKey, ownerName);
    w.balance = 0; // Seeds are earned by mining blocks or receiving trades

    wallets[walletCount] = w;
    walletCount++;

    cout << "\nWallet created successfully!\n";
    cout << "  Farmer     : " << w.ownerName << "\n";
    cout << "  Address    : " << w.address << "\n";
    cout << "  Public Key : " << w.publicKey << "\n";
    cout << "  Private Key: " << w.privateKey << " (keep secret!)\n";
    cout << "  Balance    : " << w.balance << " seeds\n";
    cout << "  Tip: Mine a block with this wallet to earn " << 50 << " seed packets!\n";
    return true;
}

// Sum of (amount + fee) for all pending transactions sent by this address in mempool
int getPendingOutgoing(Mempool &mempool, string address) {
    int pending = 0;
    for (int i = 0; i < mempool.count; i++) {
        if (mempool.transactions[i].sender == address) {
            pending += mempool.transactions[i].amount + mempool.transactions[i].fee;
        }
    }
    return pending;
}

void logRejectedTx(Stats &stats, string txId, string reason) {
    if (stats.rejectedCount < MAX_REJECTED) {
        stats.rejectedIds[stats.rejectedCount]     = txId;
        stats.rejectedReasons[stats.rejectedCount] = reason;
        stats.rejectedCount++;
    }
}

// Validate, sign, and add a new seed trade to the mempool
bool createTransaction(Wallet wallets[], int walletCount, Mempool &mempool,
                       Blockchain &chain, Stats &stats,
                       string senderAddr, string receiverAddr,
                       string seedType, int amount, int fee,
                       int unlockBlock, int &txCounter) {
    txCounter++;
    string txId = "TX-" + to_string(txCounter);

    if (mempool.count >= MAX_MEMPOOL) {
        string reason = "Mempool is full";
        logRejectedTx(stats, txId, reason);
        cout << "Rejected (" << txId << "): " << reason << ".\n";
        return false;
    }
    if (amount <= 0) {
        string reason = "Amount must be positive";
        logRejectedTx(stats, txId, reason);
        cout << "Rejected (" << txId << "): " << reason << ".\n";
        return false;
    }
    if (fee < 0) {
        string reason = "Fee cannot be negative";
        logRejectedTx(stats, txId, reason);
        cout << "Rejected (" << txId << "): " << reason << ".\n";
        return false;
    }
    if (unlockBlock < 0) {
        string reason = "Harvest unlock block cannot be negative";
        logRejectedTx(stats, txId, reason);
        cout << "Rejected (" << txId << "): " << reason << ".\n";
        return false;
    }
    if (seedType.length() == 0) {
        seedType = "Heirloom Seed";
    }

    int senderIdx   = findWalletByAddress(wallets, walletCount, senderAddr);
    int receiverIdx = findWalletByAddress(wallets, walletCount, receiverAddr);

    if (senderIdx == -1) {
        string reason = "Sender wallet does not exist";
        logRejectedTx(stats, txId, reason);
        cout << "Rejected (" << txId << "): " << reason << ".\n";
        return false;
    }
    if (receiverIdx == -1) {
        string reason = "Receiver wallet does not exist";
        logRejectedTx(stats, txId, reason);
        cout << "Rejected (" << txId << "): " << reason << ".\n";
        return false;
    }
    if (senderAddr == receiverAddr) {
        string reason = "Self-transfer is not allowed";
        logRejectedTx(stats, txId, reason);
        cout << "Rejected (" << txId << "): " << reason << ".\n";
        return false;
    }

    int available = wallets[senderIdx].balance - getPendingOutgoing(mempool, senderAddr);
    if (amount + fee > available) {
        string reason = "Insufficient balance (available: " + to_string(available) +
                        ", needed: " + to_string(amount + fee) + ")";
        logRejectedTx(stats, txId, reason);
        cout << "Rejected (" << txId << "): " << reason << ".\n";
        return false;
    }

    // Build and sign the transaction with sender's private key
    Transaction tx;
    tx.id          = txId;
    tx.sender      = senderAddr;
    tx.receiver    = receiverAddr;
    tx.seedType    = seedType;
    tx.amount      = amount;
    tx.fee         = fee;
    tx.timestamp   = (long long)time(0);
    tx.unlockBlock = unlockBlock;
    tx.status      = "pending";
    tx.signature   = signTransaction(tx, wallets[senderIdx].privateKey);

    // Quick sanity check with sender's public key
    if (!verifyTransactionSignature(tx, wallets[senderIdx].publicKey)) {
        string reason = "Signature self-check failed";
        logRejectedTx(stats, txId, reason);
        cout << "Rejected (" << txId << "): " << reason << ".\n";
        return false;
    }

    mempool.transactions[mempool.count] = tx;
    mempool.count++;

    cout << "\nTrade added to Mempool!\n";
    cout << "  ID        : " << tx.id << "\n";
    cout << "  Seed Type : " << tx.seedType << "\n";
    cout << "  From -> To: " << wallets[senderIdx].ownerName << " -> " << wallets[receiverIdx].ownerName << "\n";
    cout << "  Amount    : " << tx.amount << " seeds (Fee: " << tx.fee << ")\n";
    cout << "  Signature : " << tx.signature << " (verified with public key)\n";
    if (tx.unlockBlock > chain.length) {
        cout << "  TWIST     : LOCKED UNTIL HARVEST (Block " << tx.unlockBlock
             << "). Current next block is " << chain.length << ".\n";
    } else {
        cout << "  TWIST     : Ready for harvest (can be mined in next block).\n";
    }
    return true;
}

// Helper: remove one transaction from mempool at position pos
static void removeFromMempool(Mempool &mempool, int pos) {
    for (int i = pos; i < mempool.count - 1; i++) {
        mempool.transactions[i] = mempool.transactions[i + 1];
    }
    mempool.count--;
}

// Mine a new block: pick highest-fee UNLOCKED transactions, reward miner, solve PoW
bool mineBlock(Blockchain &chain, Mempool &mempool,
               Wallet wallets[], int walletCount,
               Stats &stats, string minerAddr, int &txCounter) {
    int minerIdx = findWalletByAddress(wallets, walletCount, minerAddr);
    if (minerIdx == -1) {
        cout << "Error: Miner wallet not found.\n";
        return false;
    }

    int nextIndex = chain.length;
    Block* newBlock = new Block;
    newBlock->index        = nextIndex;
    newBlock->timestamp    = (long long)time(0);
    newBlock->previousHash = chain.latest->hash;
    newBlock->difficulty   = chain.difficulty;
    newBlock->genesisData  = "NONE";
    newBlock->txCount      = 1; // Slot 0 is reserved for the Coinbase reward
    newBlock->nonce        = 0;
    newBlock->next         = nullptr;

    int totalFees = 0;

    // Pick up to (MAX_TX_PER_BLOCK - 1) unlocked transactions, highest fee first
    while (newBlock->txCount < MAX_TX_PER_BLOCK) {
        int bestPos = -1;
        for (int i = 0; i < mempool.count; i++) {
            // TWIST RULE: A seed cannot move before its harvest block!
            if (mempool.transactions[i].unlockBlock <= nextIndex) {
                if (bestPos == -1 || mempool.transactions[i].fee > mempool.transactions[bestPos].fee) {
                    bestPos = i;
                }
            }
        }

        if (bestPos == -1) {
            break; // No more unlocked transactions in mempool
        }

        Transaction picked = mempool.transactions[bestPos];
        removeFromMempool(mempool, bestPos);

        // Verify signature before including in block
        int sIdx = findWalletByAddress(wallets, walletCount, picked.sender);
        if (sIdx == -1 || !verifyTransactionSignature(picked, wallets[sIdx].publicKey)) {
            logRejectedTx(stats, picked.id, "Invalid signature detected during mining");
            cout << "Skipped " << picked.id << ": invalid signature.\n";
            continue;
        }

        picked.status = "confirmed";
        newBlock->transactions[newBlock->txCount] = picked;
        newBlock->txCount++;
        totalFees += picked.fee;
    }

    // Fill Slot 0: Coinbase reward transaction (base reward + all fees in this block)
    txCounter++;
    Transaction coinbase;
    coinbase.id          = "CB-" + to_string(txCounter);
    coinbase.sender      = "COINBASE";
    coinbase.receiver    = minerAddr;
    coinbase.seedType    = "Harvest Reward";
    coinbase.amount      = chain.miningReward + totalFees;
    coinbase.fee         = 0;
    coinbase.timestamp   = newBlock->timestamp;
    coinbase.unlockBlock = 0;
    coinbase.signature   = "COINBASE";
    coinbase.status      = "confirmed";
    newBlock->transactions[0] = coinbase;

    // Compute Merkle Root from all transactions in this block
    newBlock->merkleRoot = calculateMerkleRoot(newBlock->transactions, newBlock->txCount);

    // Proof-of-Work: search for a nonce whose block hash meets difficulty
    clock_t startTime = clock();
    long long attempts = 0;
    while (true) {
        attempts++;
        newBlock->hash = calculateBlockHash(*newBlock);
        if (meetsDifficulty(newBlock->hash, newBlock->difficulty)) {
            break;
        }
        newBlock->nonce++;
    }
    double elapsed = (double)(clock() - startTime) / CLOCKS_PER_SEC;

    // Link the new block onto the end of our pointer chain
    chain.latest->next = newBlock;
    chain.latest       = newBlock;
    chain.length++;

    // Apply all balance updates from this block
    for (int i = 0; i < newBlock->txCount; i++) {
        Transaction tx = newBlock->transactions[i];
        int rIdx = findWalletByAddress(wallets, walletCount, tx.receiver);
        if (tx.sender != "COINBASE") {
            int sIdx = findWalletByAddress(wallets, walletCount, tx.sender);
            if (sIdx != -1) {
                wallets[sIdx].balance -= (tx.amount + tx.fee);
            }
        }
        if (rIdx != -1) {
            wallets[rIdx].balance += tx.amount;
        }
    }

    // Update session statistics
    stats.blocksMined++;
    stats.totalTransactions  += newBlock->txCount;
    stats.totalMiningTime    += elapsed;
    stats.totalHashAttempts  += attempts;
    stats.totalFeesCollected += totalFees;

    cout << "\n===== BLOCK " << newBlock->index << " MINED! =====\n";
    cout << "  Miner        : " << wallets[minerIdx].ownerName << " (" << minerAddr << ")\n";
    cout << "  Block Hash   : " << newBlock->hash << "\n";
    cout << "  Previous Hash: " << newBlock->previousHash << "\n";
    cout << "  Merkle Root  : " << newBlock->merkleRoot << "\n";
    cout << "  Nonce Found  : " << newBlock->nonce << "\n";
    cout << "  Hash Attempts: " << attempts << "\n";
    cout << "  Time Taken   : " << elapsed << " seconds\n";
    cout << "  Transactions : " << newBlock->txCount << " (1 coinbase + " << (newBlock->txCount - 1) << " trades)\n";
    cout << "  Miner Earned : " << coinbase.amount << " seeds (" << chain.miningReward
         << " reward + " << totalFees << " fees)\n";

    // Count how many trades are still waiting in mempool for future harvest blocks
    int lockedCount = 0;
    for (int i = 0; i < mempool.count; i++) {
        if (mempool.transactions[i].unlockBlock > nextIndex) {
            lockedCount++;
        }
    }
    if (lockedCount > 0) {
        cout << "  Note: " << lockedCount
             << " trade(s) stayed in Mempool (LOCKED until their harvest block).\n";
    }
    cout << "===========================\n";
    return true;
}

// Walk the entire linked chain with pointers and verify (a)-(f) + Time-Lock twist
bool verifyChain(Blockchain &chain, Wallet wallets[], int walletCount) {
    if (chain.genesis == nullptr) {
        cout << "VERIFICATION FAILED: Blockchain is empty!\n";
        return false;
    }

    // Temporary simulated balances starting from 0 to verify rule (f)
    int simBalances[MAX_WALLETS];
    for (int i = 0; i < walletCount; i++) {
        simBalances[i] = 0;
    }

    // Track every seen transaction ID to detect double-spends
    string seenTxIds[MAX_SEEN_TX];
    int seenCount = 0;

    Block* curr = chain.genesis;
    Block* prev = nullptr;
    int expectedIndex = 0;

    while (curr != nullptr) {
        bool blockOk = true;
        cout << "Checking Block " << curr->index << "... ";

        // Index sequence check
        if (curr->index != expectedIndex) {
            if (blockOk) cout << "FAILED!\n";
            cout << "  [Index Error] Expected block index " << expectedIndex
                 << " but found " << curr->index << ".\n";
            blockOk = false;
        }

        // (b) Check previous-hash link
        if (expectedIndex == 0) {
            if (curr->previousHash != "NONE") {
                if (blockOk) cout << "FAILED!\n";
                cout << "  [(b) Link Error] Genesis previousHash must be NONE, found: "
                     << curr->previousHash << "\n";
                blockOk = false;
            }
        } else {
            if (curr->previousHash != prev->hash) {
                if (blockOk) cout << "FAILED!\n";
                cout << "  [(b) Link Error] previousHash (" << curr->previousHash
                     << ") does not match Block " << prev->index
                     << " hash (" << prev->hash << ").\n";
                blockOk = false;
            }
        }

        // (a) Recompute block hash
        string recomputedHash = calculateBlockHash(*curr);
        if (recomputedHash != curr->hash) {
            if (blockOk) cout << "FAILED!\n";
            cout << "  [(a) Hash Mismatch] Stored hash is " << curr->hash
                 << ", recomputed hash is " << recomputedHash << ".\n";
            blockOk = false;
        }

        // (c) Check Proof-of-Work condition
        if (!meetsDifficulty(curr->hash, curr->difficulty)) {
            if (blockOk) cout << "FAILED!\n";
            cout << "  [(c) PoW Error] Hash " << curr->hash
                 << " does not satisfy difficulty " << curr->difficulty << ".\n";
            blockOk = false;
        }

        // (d) Recompute Merkle root
        if (curr->txCount < 0 || curr->txCount > MAX_TX_PER_BLOCK) {
            if (blockOk) cout << "FAILED!\n";
            cout << "  [(d) Block Error] Invalid transaction count: " << curr->txCount << ".\n";
            blockOk = false;
        } else {
            string recomputedMerkle = calculateMerkleRoot(curr->transactions, curr->txCount);
            if (recomputedMerkle != curr->merkleRoot) {
                if (blockOk) cout << "FAILED!\n";
                cout << "  [(d) Merkle Root Mismatch] Stored root is " << curr->merkleRoot
                     << ", recomputed root is " << recomputedMerkle << ".\n";
                blockOk = false;
            }

            // (e) Signatures + Time-Lock twist + (f) Balances & Double-Spends
            int coinbaseCount = 0;
            int coinbaseAmount = 0;
            int blockFees = 0;

            for (int i = 0; i < curr->txCount; i++) {
                Transaction tx = curr->transactions[i];

                // Check for duplicate transaction ID (double-spend)
                bool isDuplicate = false;
                for (int k = 0; k < seenCount; k++) {
                    if (seenTxIds[k] == tx.id) {
                        isDuplicate = true;
                        break;
                    }
                }
                if (isDuplicate) {
                    if (blockOk) cout << "FAILED!\n";
                    cout << "  [(f) Double-Spend] Duplicate transaction ID found: " << tx.id << ".\n";
                    blockOk = false;
                } else if (seenCount < MAX_SEEN_TX) {
                    seenTxIds[seenCount] = tx.id;
                    seenCount++;
                }

                // Check positive amount & non-negative fee
                if (tx.amount <= 0 || tx.fee < 0) {
                    if (blockOk) cout << "FAILED!\n";
                    cout << "  [(f) Invalid Value] Transaction " << tx.id
                         << " has invalid amount (" << tx.amount << ") or fee (" << tx.fee << ").\n";
                    blockOk = false;
                }

                // TWIST CHECK: Time-locked harvest cycle rule
                if (tx.unlockBlock > curr->index) {
                    if (blockOk) cout << "FAILED!\n";
                    cout << "  [Time-Lock Violation] Transaction " << tx.id
                         << " is locked until harvest Block " << tx.unlockBlock
                         << " but was included early in Block " << curr->index << ".\n";
                    blockOk = false;
                }

                int rIdx = findWalletByAddress(wallets, walletCount, tx.receiver);
                if (rIdx == -1) {
                    if (blockOk) cout << "FAILED!\n";
                    cout << "  [(e) Unknown Receiver] Wallet " << tx.receiver
                         << " in transaction " << tx.id << " does not exist.\n";
                    blockOk = false;
                }

                if (tx.sender == "COINBASE") {
                    coinbaseCount++;
                    coinbaseAmount = tx.amount;
                    if (expectedIndex == 0 || coinbaseCount > 1) {
                        if (blockOk) cout << "FAILED!\n";
                        cout << "  [(f) Coinbase Error] Unexpected extra coinbase transaction in Block "
                             << curr->index << ".\n";
                        blockOk = false;
                    }
                    if (rIdx != -1) {
                        simBalances[rIdx] += tx.amount;
                    }
                } else {
                    if (tx.sender == tx.receiver) {
                        if (blockOk) cout << "FAILED!\n";
                        cout << "  [(f) Self-Transfer] Transaction " << tx.id
                             << " sends to itself.\n";
                        blockOk = false;
                    }

                    int sIdx = findWalletByAddress(wallets, walletCount, tx.sender);
                    if (sIdx == -1) {
                        if (blockOk) cout << "FAILED!\n";
                        cout << "  [(e) Unknown Sender] Wallet " << tx.sender
                             << " in transaction " << tx.id << " does not exist.\n";
                        blockOk = false;
                    } else {
                        // (e) Digital Signature check using sender's public key
                        if (!verifyTransactionSignature(tx, wallets[sIdx].publicKey)) {
                            if (blockOk) cout << "FAILED!\n";
                            cout << "  [(e) Invalid Signature] Transaction " << tx.id
                                 << " signature does not match sender's public key!\n";
                            blockOk = false;
                        }

                        // (f) Balance check (must never go negative)
                        simBalances[sIdx] -= (tx.amount + tx.fee);
                        if (simBalances[sIdx] < 0) {
                            if (blockOk) cout << "FAILED!\n";
                            cout << "  [(f) Negative Balance / Double-Spend] Wallet "
                                 << wallets[sIdx].ownerName << " (" << tx.sender
                                 << ") went to " << simBalances[sIdx]
                                 << " on transaction " << tx.id << ".\n";
                            blockOk = false;
                        }
                    }

                    blockFees += tx.fee;
                    if (rIdx != -1) {
                        simBalances[rIdx] += tx.amount;
                    }
                }
            }

            // Verify coinbase reward was not tampered with
            if (coinbaseCount == 1 && coinbaseAmount != chain.miningReward + blockFees) {
                if (blockOk) cout << "FAILED!\n";
                cout << "  [(f) Coinbase Tamper] Coinbase amount is " << coinbaseAmount
                     << ", expected " << (chain.miningReward + blockFees) << ".\n";
                blockOk = false;
            }
        }

        if (!blockOk) {
            cout << "\n>>> CHAIN VERIFICATION FAILED! First broken block: Block "
                 << curr->index << " <<<\n";
            return false;
        }

        cout << "OK\n";
        prev = curr;
        curr = curr->next;
        expectedIndex++;
    }

    // Also verify each stored wallet balance matches the ledger replay
    for (int i = 0; i < walletCount; i++) {
        if (wallets[i].balance != simBalances[i]) {
            cout << "\n>>> CHAIN VERIFICATION FAILED! Wallet balance tampered for "
                 << wallets[i].ownerName << " (stored: " << wallets[i].balance
                 << ", ledger replay: " << simBalances[i] << ") <<<\n";
            return false;
        }
    }

    cout << "\n>>> CHAIN VERIFIED SUCCESSFULLY! All " << expectedIndex
         << " block(s) are valid. <<<\n";
    return true;
}

Block* getBlockByIndex(Blockchain &chain, int index) {
    Block* curr = chain.genesis;
    while (curr != nullptr) {
        if (curr->index == index) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

// Deliberately tamper with the chain in memory and prove the verifier catches it
void runTamperDemo(Blockchain &chain, Wallet wallets[], int walletCount) {
    cout << "\n===== TAMPER & ATTACK DEMONSTRATION =====\n";
    cout << "Warning: This modifies the chain in memory! Save first if you want to keep it.\n";
    cout << "1. Tamper with Genesis Block message (Block 0)\n";
    cout << "2. Modify a transaction amount in a mined block\n";
    cout << "3. Forge/corrupt a transaction signature\n";
    cout << "4. Break a block's previous-hash link\n";
    cout << "5. Violate harvest time-lock (set unlockBlock > block index)\n";
    cout << "0. Cancel\n";
    cout << "Choose attack: ";

    int choice;
    if (!(cin >> choice)) {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Invalid input.\n";
        return;
    }
    cin.ignore(10000, '\n');

    if (choice == 0) {
        return;
    }

    if (choice == 1) {
        chain.genesis->genesisData += " [HACKED]";
        cout << "\n[Attack] Appended \" [HACKED]\" to Block 0 genesisData.\n";
        cout << "Running verifier now...\n\n";
        verifyChain(chain, wallets, walletCount);
        return;
    }

    if (chain.length < 2) {
        cout << "Mine at least 1 block first to run this attack.\n";
        return;
    }

    cout << "Enter block index to attack (1 to " << (chain.length - 1) << "): ";
    int idx;
    if (!(cin >> idx)) {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Invalid input.\n";
        return;
    }
    cin.ignore(10000, '\n');

    Block* target = getBlockByIndex(chain, idx);
    if (target == nullptr || idx == 0) {
        cout << "Invalid block index.\n";
        return;
    }

    if (choice == 2) {
        if (target->txCount == 0) {
            cout << "No transactions in this block.\n";
            return;
        }
        int txPos = (target->txCount > 1) ? 1 : 0; // Prefer a user trade if available
        target->transactions[txPos].amount += 1000;
        cout << "\n[Attack] Increased amount of " << target->transactions[txPos].id
             << " in Block " << idx << " by +1000 seeds!\n";
    } else if (choice == 3) {
        if (target->txCount < 2) {
            cout << "Block " << idx << " only has a coinbase tx. Pick a block with a signed trade.\n";
            return;
        }
        target->transactions[1].signature = "99999";
        cout << "\n[Attack] Replaced signature of " << target->transactions[1].id
             << " in Block " << idx << " with fake signature 99999!\n";
    } else if (choice == 4) {
        target->previousHash = "deadbeef";
        cout << "\n[Attack] Changed Block " << idx << " previousHash to deadbeef!\n";
    } else if (choice == 5) {
        if (target->txCount == 0) {
            cout << "No transactions in this block.\n";
            return;
        }
        int txPos = (target->txCount > 1) ? 1 : 0;
        target->transactions[txPos].unlockBlock = idx + 10;
        cout << "\n[Attack] Changed harvest unlockBlock of " << target->transactions[txPos].id
             << " to Block " << (idx + 10) << " (after Block " << idx << ")!\n";
    } else {
        cout << "Invalid choice.\n";
        return;
    }

    cout << "Running verifier now...\n\n";
    verifyChain(chain, wallets, walletCount);
}
