#ifndef STORAGE_H
#define STORAGE_H

#include "types.h"

// File persistence (human-readable format for Save / Load and Tamper Challenge)
bool saveLedger(string filename, Blockchain &chain, Wallet wallets[], int walletCount,
                Mempool &mempool, Stats &stats, int txCounter);

bool loadLedger(string filename, Blockchain &chain, Wallet wallets[], int &walletCount,
                Mempool &mempool, Stats &stats, int &txCounter);

// Chain Explorer views
void showBlockList(Blockchain &chain);
void showBlockDetails(Blockchain &chain, int index);
void showWallets(Wallet wallets[], int walletCount, Mempool &mempool);
void showTransactionHistory(Blockchain &chain, Mempool &mempool);

// Statistics & Summary Report
void showStatisticsReport(Blockchain &chain, Wallet wallets[], int walletCount, Stats &stats);

#endif
