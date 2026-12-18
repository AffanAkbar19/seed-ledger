#ifndef CHAIN_H
#define CHAIN_H

#include "types.h"

// Initialization and memory cleanup
void initBlockchain(Blockchain &chain, Mempool &mempool, Stats &stats);
void freeBlockchain(Blockchain &chain);

// Wallet helpers
int findWalletByAddress(Wallet wallets[], int walletCount, string address);
int findWalletByName(Wallet wallets[], int walletCount, string ownerName);
bool createWallet(Wallet wallets[], int &walletCount, string ownerName);
int getPendingOutgoing(Mempool &mempool, string address);

// Rejected transaction logging
void logRejectedTx(Stats &stats, string txId, string reason);

// Transactions and mining (includes Time-Locked / Harvest Cycle twist)
bool createTransaction(Wallet wallets[], int walletCount, Mempool &mempool,
                       Blockchain &chain, Stats &stats,
                       string senderAddr, string receiverAddr,
                       string seedType, int amount, int fee,
                       int unlockBlock, int &txCounter);

bool mineBlock(Blockchain &chain, Mempool &mempool,
               Wallet wallets[], int walletCount,
               Stats &stats, string minerAddr, int &txCounter);

// Full pointer-based verification (checks a-f + time-lock twist)
bool verifyChain(Blockchain &chain, Wallet wallets[], int walletCount);

// Helper to get a block pointer by index
Block* getBlockByIndex(Blockchain &chain, int index);

// Tamper & attack demonstration menu
void runTamperDemo(Blockchain &chain, Wallet wallets[], int walletCount);

#endif
