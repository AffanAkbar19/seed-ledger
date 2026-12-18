#ifndef CRYPTO_H
#define CRYPTO_H

#include "types.h"

// Custom MASH-32 hash function (seeded with team CMS IDs)
unsigned int mash32Number(string input);
string mash32(string input);
void runAvalancheDemo();

// Toy RSA digital signature functions
unsigned int modPow(unsigned int base, unsigned int exp, unsigned int mod);
void generateKeyPair(string ownerName, int walletNumber, unsigned int &pubKey, unsigned int &privKey);
string deriveAddress(unsigned int pubKey, string ownerName);
string transactionDataString(Transaction tx);
string signTransaction(Transaction tx, unsigned int privKey);
bool verifyTransactionSignature(Transaction tx, unsigned int pubKey);

// Transaction hash, Merkle root, and Block hash
string hashTransaction(Transaction tx);
string calculateMerkleRoot(Transaction txs[], int count);
string calculateBlockHash(Block b);
bool meetsDifficulty(string hash, int difficulty);

#endif
