#ifndef TYPES_H
#define TYPES_H

#include <string>
using namespace std;

// Team CMS IDs used inside our custom MASH-32 hash function
const unsigned int CMS_ALIYAN = 585981;
const unsigned int CMS_AFFAN  = 592135;
const unsigned int CMS_YAHYA  = 604750;

// Fixed array sizes (simple arrays, no complex STL containers)
const int MAX_WALLETS      = 50;
const int MAX_TX_PER_BLOCK = 10;
const int MAX_MEMPOOL      = 50;
const int MAX_REJECTED     = 100;
const int MAX_SEEN_TX      = 500;

// Mini-RSA constants for toy digital signatures (p = 251, q = 257)
const unsigned int RSA_N   = 64507; // 251 * 257
const unsigned int RSA_PHI = 64000; // (251 - 1) * (257 - 1)

// Farmer wallet
struct Wallet {
    string ownerName;
    string address;
    unsigned int publicKey;
    unsigned int privateKey;
    int balance;
};

// One heirloom seed trade (or mining reward)
struct Transaction {
    string id;
    string sender;      // Sender wallet address (or "COINBASE")
    string receiver;    // Receiver wallet address
    string seedType;    // Kind of heirloom seed traded
    int amount;         // Number of seed packets
    int fee;            // Fee paid to the miner
    long long timestamp;
    int unlockBlock;    // TWIST: trade is locked until chain reaches this harvest block
    string signature;   // Digital signature created with sender's private key
    string status;      // "pending", "confirmed", or "rejected"
};

// One block in the linked chain
struct Block {
    int index;
    long long timestamp;
    string previousHash;
    string merkleRoot;
    unsigned int nonce;
    int difficulty;
    string genesisData; // Team identity & message on Block 0 ("NONE" on other blocks)
    Transaction transactions[MAX_TX_PER_BLOCK];
    int txCount;
    string hash;
    Block* next;        // Pointer to the next block in the chain
};

// Waiting room for pending transactions
struct Mempool {
    Transaction transactions[MAX_MEMPOOL];
    int count;
};

// The complete Seed Ledger blockchain
struct Blockchain {
    Block* genesis;     // Pointer to Block 0
    Block* latest;      // Pointer to the newest block
    int length;
    int difficulty;     // Number of leading '0' hex chars required
    int miningReward;   // Seed packets rewarded per mined block
};

// Session statistics for the summary report
struct Stats {
    int blocksMined;
    int totalTransactions;
    double totalMiningTime;
    long long totalHashAttempts;
    int totalFeesCollected;
    string rejectedIds[MAX_REJECTED];
    string rejectedReasons[MAX_REJECTED];
    int rejectedCount;
};

#endif
