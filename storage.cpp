#include "storage.h"
#include "chain.h"
#include <iostream>
#include <fstream>

// Read a "key=value" line and return the value part after '='
static string readFieldValue(ifstream &in) {
    string line = "";
    getline(in, line);
    // Strip trailing '\r' if file was edited on Windows Notepad
    if (line.length() > 0 && line[line.length() - 1] == '\r') {
        line = line.substr(0, line.length() - 1);
    }
    int pos = (int)line.find('=');
    if (pos == -1) {
        return line;
    }
    return line.substr(pos + 1);
}

// Safely convert string to long long (returns 0 on bad input without crashing)
static long long safeToLongLong(string s) {
    if (s.length() == 0) return 0;
    bool neg = false;
    int start = 0;
    if (s[0] == '-') {
        neg = true;
        start = 1;
    }
    long long val = 0;
    for (int i = start; i < (int)s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') return 0;
        val = val * 10 + (s[i] - '0');
    }
    return neg ? -val : val;
}

static void writeTransaction(ofstream &out, Transaction tx) {
    out << "TX\n";
    out << "id=" << tx.id << "\n";
    out << "sender=" << tx.sender << "\n";
    out << "receiver=" << tx.receiver << "\n";
    out << "seedType=" << tx.seedType << "\n";
    out << "amount=" << tx.amount << "\n";
    out << "fee=" << tx.fee << "\n";
    out << "timestamp=" << tx.timestamp << "\n";
    out << "unlockBlock=" << tx.unlockBlock << "\n";
    out << "signature=" << tx.signature << "\n";
    out << "status=" << tx.status << "\n";
}

static Transaction readTransaction(ifstream &in) {
    string header;
    getline(in, header); // "TX"
    Transaction tx;
    tx.id          = readFieldValue(in);
    tx.sender      = readFieldValue(in);
    tx.receiver    = readFieldValue(in);
    tx.seedType    = readFieldValue(in);
    tx.amount      = (int)safeToLongLong(readFieldValue(in));
    tx.fee         = (int)safeToLongLong(readFieldValue(in));
    tx.timestamp   = safeToLongLong(readFieldValue(in));
    tx.unlockBlock = (int)safeToLongLong(readFieldValue(in));
    tx.signature   = readFieldValue(in);
    tx.status      = readFieldValue(in);
    return tx;
}

// Save the complete blockchain, wallets, mempool, and stats to a readable text file
bool saveLedger(string filename, Blockchain &chain, Wallet wallets[], int walletCount,
                Mempool &mempool, Stats &stats, int txCounter) {
    ofstream out(filename);
    if (!out.is_open()) {
        cout << "Error: Could not open \"" << filename << "\" for writing.\n";
        return false;
    }

    out << "CHAIN_CONFIG\n";
    out << "difficulty=" << chain.difficulty << "\n";
    out << "miningReward=" << chain.miningReward << "\n";
    out << "txCounter=" << txCounter << "\n";

    out << "STATS\n";
    out << "blocksMined=" << stats.blocksMined << "\n";
    out << "totalTransactions=" << stats.totalTransactions << "\n";
    out << "totalMiningTimeMs=" << (long long)(stats.totalMiningTime * 1000.0) << "\n";
    out << "totalHashAttempts=" << stats.totalHashAttempts << "\n";
    out << "totalFeesCollected=" << stats.totalFeesCollected << "\n";

    out << "WALLETS\n";
    out << "walletCount=" << walletCount << "\n";
    for (int i = 0; i < walletCount; i++) {
        out << "WALLET\n";
        out << "ownerName=" << wallets[i].ownerName << "\n";
        out << "address=" << wallets[i].address << "\n";
        out << "publicKey=" << wallets[i].publicKey << "\n";
        out << "privateKey=" << wallets[i].privateKey << "\n";
        out << "balance=" << wallets[i].balance << "\n";
    }

    out << "MEMPOOL\n";
    out << "mempoolCount=" << mempool.count << "\n";
    for (int i = 0; i < mempool.count; i++) {
        writeTransaction(out, mempool.transactions[i]);
    }

    out << "BLOCKS\n";
    out << "blockCount=" << chain.length << "\n";
    Block* curr = chain.genesis;
    while (curr != nullptr) {
        out << "BLOCK\n";
        out << "index=" << curr->index << "\n";
        out << "timestamp=" << curr->timestamp << "\n";
        out << "previousHash=" << curr->previousHash << "\n";
        out << "merkleRoot=" << curr->merkleRoot << "\n";
        out << "nonce=" << curr->nonce << "\n";
        out << "difficulty=" << curr->difficulty << "\n";
        out << "genesisData=" << curr->genesisData << "\n";
        out << "hash=" << curr->hash << "\n";
        out << "txCount=" << curr->txCount << "\n";
        for (int i = 0; i < curr->txCount; i++) {
            writeTransaction(out, curr->transactions[i]);
        }
        curr = curr->next;
    }

    out.close();
    cout << "Ledger saved successfully to \"" << filename << "\"!\n";
    return true;
}

// Load blockchain, wallets, and mempool from file, then immediately verify it
bool loadLedger(string filename, Blockchain &chain, Wallet wallets[], int &walletCount,
                Mempool &mempool, Stats &stats, int &txCounter) {
    ifstream in(filename);
    if (!in.is_open()) {
        cout << "Error: Could not open \"" << filename << "\" for reading.\n";
        return false;
    }

    // Free current chain before loading a new one (prevents memory leaks!)
    freeBlockchain(chain);

    string section;
    getline(in, section); // "CHAIN_CONFIG"
    chain.difficulty   = (int)safeToLongLong(readFieldValue(in));
    chain.miningReward = (int)safeToLongLong(readFieldValue(in));
    txCounter          = (int)safeToLongLong(readFieldValue(in));

    getline(in, section); // "STATS"
    stats.blocksMined        = (int)safeToLongLong(readFieldValue(in));
    stats.totalTransactions  = (int)safeToLongLong(readFieldValue(in));
    stats.totalMiningTime    = (double)safeToLongLong(readFieldValue(in)) / 1000.0;
    stats.totalHashAttempts  = safeToLongLong(readFieldValue(in));
    stats.totalFeesCollected = (int)safeToLongLong(readFieldValue(in));

    getline(in, section); // "WALLETS"
    walletCount = (int)safeToLongLong(readFieldValue(in));
    if (walletCount > MAX_WALLETS) walletCount = MAX_WALLETS;
    for (int i = 0; i < walletCount; i++) {
        getline(in, section); // "WALLET"
        wallets[i].ownerName  = readFieldValue(in);
        wallets[i].address    = readFieldValue(in);
        wallets[i].publicKey  = (unsigned int)safeToLongLong(readFieldValue(in));
        wallets[i].privateKey = (unsigned int)safeToLongLong(readFieldValue(in));
        wallets[i].balance    = (int)safeToLongLong(readFieldValue(in));
    }

    getline(in, section); // "MEMPOOL"
    mempool.count = (int)safeToLongLong(readFieldValue(in));
    if (mempool.count > MAX_MEMPOOL) mempool.count = MAX_MEMPOOL;
    for (int i = 0; i < mempool.count; i++) {
        mempool.transactions[i] = readTransaction(in);
    }

    getline(in, section); // "BLOCKS"
    int blockCount = (int)safeToLongLong(readFieldValue(in));
    for (int i = 0; i < blockCount; i++) {
        getline(in, section); // "BLOCK"
        Block* b = new Block;
        b->index        = (int)safeToLongLong(readFieldValue(in));
        b->timestamp    = safeToLongLong(readFieldValue(in));
        b->previousHash = readFieldValue(in);
        b->merkleRoot   = readFieldValue(in);
        b->nonce        = (unsigned int)safeToLongLong(readFieldValue(in));
        b->difficulty   = (int)safeToLongLong(readFieldValue(in));
        b->genesisData  = readFieldValue(in);
        b->hash         = readFieldValue(in);
        b->txCount      = (int)safeToLongLong(readFieldValue(in));
        b->next         = nullptr;

        int safeTx = b->txCount;
        if (safeTx > MAX_TX_PER_BLOCK) safeTx = MAX_TX_PER_BLOCK;
        for (int t = 0; t < safeTx; t++) {
            b->transactions[t] = readTransaction(in);
        }

        if (chain.genesis == nullptr) {
            chain.genesis = b;
            chain.latest  = b;
        } else {
            chain.latest->next = b;
            chain.latest       = b;
        }
        chain.length++;
    }

    in.close();
    cout << "\nLoaded " << chain.length << " block(s), " << walletCount
         << " wallet(s), and " << mempool.count << " pending trade(s) from \""
         << filename << "\".\n";
    cout << "Verifying loaded chain now...\n\n";
    return verifyChain(chain, wallets, walletCount);
}

// Explorer 1: Summary list of all blocks
void showBlockList(Blockchain &chain) {
    cout << "\n===== BLOCK LIST (" << chain.length << " blocks) =====\n";
    Block* curr = chain.genesis;
    while (curr != nullptr) {
        cout << "Block #" << curr->index
             << " | Hash: " << curr->hash
             << " | Prev: " << curr->previousHash
             << " | Nonce: " << curr->nonce
             << " | Txs: " << curr->txCount << "\n";
        curr = curr->next;
    }
    cout << "==================================\n";
}

// Explorer 2: Detailed view of one block
void showBlockDetails(Blockchain &chain, int index) {
    Block* b = getBlockByIndex(chain, index);
    if (b == nullptr) {
        cout << "Block #" << index << " not found.\n";
        return;
    }

    cout << "\n===== BLOCK #" << b->index << " DETAILS =====\n";
    cout << "Timestamp    : " << b->timestamp << "\n";
    cout << "Hash         : " << b->hash << "\n";
    cout << "Previous Hash: " << b->previousHash << "\n";
    cout << "Merkle Root  : " << b->merkleRoot << "\n";
    cout << "Nonce        : " << b->nonce << "\n";
    cout << "Difficulty   : " << b->difficulty << "\n";
    if (b->index == 0) {
        cout << "Genesis Data : " << b->genesisData << "\n";
    }
    cout << "Transactions : " << b->txCount << "\n";
    for (int i = 0; i < b->txCount; i++) {
        Transaction tx = b->transactions[i];
        cout << "  [" << i + 1 << "] " << tx.id
             << " | " << tx.sender << " -> " << tx.receiver
             << " | Seed: " << tx.seedType
             << " | Amount: " << tx.amount
             << " | Fee: " << tx.fee
             << " | Harvest Block: " << tx.unlockBlock
             << " | Sig: " << tx.signature
             << " | " << tx.status << "\n";
    }
    cout << "================================\n";
}

// Explorer 3: All farmer wallets and balances
void showWallets(Wallet wallets[], int walletCount, Mempool &mempool) {
    cout << "\n===== FARMER WALLETS (" << walletCount << ") =====\n";
    if (walletCount == 0) {
        cout << "No wallets created yet.\n";
    }
    for (int i = 0; i < walletCount; i++) {
        int pendingOut = getPendingOutgoing(mempool, wallets[i].address);
        cout << "[" << i + 1 << "] " << wallets[i].ownerName
             << " | Address: " << wallets[i].address
             << " | PubKey: " << wallets[i].publicKey
             << " | Balance: " << wallets[i].balance << " seeds";
        if (pendingOut > 0) {
            cout << " (Pending out: " << pendingOut << ")";
        }
        cout << "\n";
    }
    cout << "=================================\n";
}

// Explorer 4: Full transaction history (confirmed blocks + pending mempool)
void showTransactionHistory(Blockchain &chain, Mempool &mempool) {
    cout << "\n===== CONFIRMED TRANSACTIONS =====\n";
    int confirmedCount = 0;
    Block* curr = chain.genesis;
    while (curr != nullptr) {
        for (int i = 0; i < curr->txCount; i++) {
            Transaction tx = curr->transactions[i];
            cout << "Block #" << curr->index << " | " << tx.id
                 << " | " << tx.sender << " -> " << tx.receiver
                 << " | " << tx.seedType
                 << " | Amt: " << tx.amount << " (Fee: " << tx.fee << ")"
                 << " | Harvest: Block " << tx.unlockBlock << "\n";
            confirmedCount++;
        }
        curr = curr->next;
    }
    if (confirmedCount == 0) {
        cout << "No confirmed transactions yet.\n";
    }

    cout << "\n===== PENDING MEMPOOL (" << mempool.count << ") =====\n";
    if (mempool.count == 0) {
        cout << "Mempool is empty.\n";
    }
    for (int i = 0; i < mempool.count; i++) {
        Transaction tx = mempool.transactions[i];
        string lockState = (tx.unlockBlock > chain.length)
                               ? ("LOCKED until Block " + to_string(tx.unlockBlock))
                               : "READY FOR HARVEST";
        cout << tx.id << " | " << tx.sender << " -> " << tx.receiver
             << " | " << tx.seedType
             << " | Amt: " << tx.amount << " | Fee: " << tx.fee
             << " | [" << lockState << "]\n";
    }
    cout << "==================================\n";
}

// Session Statistics & Summary Report
void showStatisticsReport(Blockchain &chain, Wallet wallets[], int walletCount, Stats &stats) {
    cout << "\n========================================\n";
    cout << "   THE SEED LEDGER - SUMMARY REPORT\n";
    cout << "========================================\n";
    cout << "Chain Length (incl. Genesis): " << chain.length << " block(s)\n";
    cout << "Blocks Mined                : " << stats.blocksMined << "\n";
    cout << "Total Confirmed Transactions: " << stats.totalTransactions << "\n";

    double avgTime = (stats.blocksMined > 0) ? (stats.totalMiningTime / stats.blocksMined) : 0.0;
    cout << "Average Mining Time         : " << avgTime << " seconds\n";
    cout << "Total Hash Attempts         : " << stats.totalHashAttempts << "\n";
    cout << "Total Fees Collected        : " << stats.totalFeesCollected << " seeds\n";

    if (walletCount > 0) {
        int richest = 0;
        for (int i = 1; i < walletCount; i++) {
            if (wallets[i].balance > wallets[richest].balance) {
                richest = i;
            }
        }
        cout << "Richest Farmer Wallet       : " << wallets[richest].ownerName
             << " (" << wallets[richest].address << ") - "
             << wallets[richest].balance << " seeds\n";
    } else {
        cout << "Richest Farmer Wallet       : None\n";
    }

    cout << "Rejected Transactions       : " << stats.rejectedCount << "\n";
    for (int i = 0; i < stats.rejectedCount; i++) {
        cout << "  - " << stats.rejectedIds[i] << ": " << stats.rejectedReasons[i] << "\n";
    }
    cout << "========================================\n";
}
