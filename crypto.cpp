#include "crypto.h"
#include <iostream>

// Convert a 32-bit unsigned integer into an 8-character lowercase hex string
static string toHex32(unsigned int value) {
    const string hexChars = "0123456789abcdef";
    string result = "00000000";
    for (int i = 7; i >= 0; i--) {
        result[i] = hexChars[value & 15u];
        value = value >> 4;
    }
    return result;
}

// Convert a 32-bit unsigned integer into a 32-character binary string (for avalanche demo)
static string toBinary32(unsigned int value) {
    string bits = "";
    for (int i = 31; i >= 0; i--) {
        if ((value >> i) & 1u) {
            bits += '1';
        } else {
            bits += '0';
        }
    }
    return bits;
}

// Safely parse an unsigned integer from a string (returns false if tampered with letters)
static bool parseUnsignedInt(string text, unsigned int &outValue) {
    if (text.length() == 0) {
        return false;
    }
    unsigned long long total = 0;
    for (int i = 0; i < (int)text.length(); i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
        total = total * 10 + (unsigned int)(text[i] - '0');
        if (total > 4294967295ULL) {
            return false;
        }
    }
    outValue = (unsigned int)total;
    return true;
}

// Custom MASH-32 hash returning a 32-bit number
// Mixes all three team CMS IDs (585981, 592135, 604750) into every step
unsigned int mash32Number(string input) {
    // Step 1: Start with a seed built from our three CMS IDs
    unsigned int h = CMS_ALIYAN ^ (CMS_AFFAN << 5) ^ (CMS_YAHYA << 11);

    // Step 2: Mix each character of the input with our CMS IDs
    for (int i = 0; i < (int)input.length(); i++) {
        unsigned int ch = (unsigned char)input[i];
        h = h ^ (ch + CMS_ALIYAN);
        h = h * (CMS_AFFAN | 1u);       // Odd multiplier keeps all 32 bits active
        h = (h << 7) | (h >> 25);       // Rotate left by 7 bits
        h = h + CMS_YAHYA + (unsigned int)i;
    }

    // Step 3: Final avalanche mixing (3 simple rounds)
    for (int r = 0; r < 3; r++) {
        h = h ^ (h >> 16);
        h = h * (CMS_ALIYAN | 1u);
        h = h ^ (h >> 13);
        h = h * (CMS_YAHYA | 1u);
        h = h ^ (h >> 16);
    }

    return h;
}

// Custom MASH-32 hash returning an 8-character hex code
string mash32(string input) {
    return toHex32(mash32Number(input));
}

// Show how changing 1 character flips ~half of the 32 bits
void runAvalancheDemo() {
    string a = "TRANSFER 42";
    string b = "TRANSFER 43";

    unsigned int ha = mash32Number(a);
    unsigned int hb = mash32Number(b);
    unsigned int diff = ha ^ hb;

    int flippedBits = 0;
    for (int i = 0; i < 32; i++) {
        if ((diff >> i) & 1u) {
            flippedBits++;
        }
    }

    cout << "\n===== MASH-32 AVALANCHE DEMO =====\n";
    cout << "CMS IDs mixed in: " << CMS_ALIYAN << ", " << CMS_AFFAN << ", " << CMS_YAHYA << "\n\n";
    cout << "Input 1 : \"" << a << "\"\n";
    cout << "Hex 1   : " << toHex32(ha) << "\n";
    cout << "Bits 1  : " << toBinary32(ha) << "\n\n";
    cout << "Input 2 : \"" << b << "\"\n";
    cout << "Hex 2   : " << toHex32(hb) << "\n";
    cout << "Bits 2  : " << toBinary32(hb) << "\n\n";
    cout << "Diff    : " << toBinary32(diff) << " (1 = bit flipped)\n";
    cout << "Flipped : " << flippedBits << " / 32 bits (" << (flippedBits * 100 / 32) << "%)\n";
    cout << "==================================\n";
}

// Fast modular exponentiation: computes (base ^ exp) % mod without overflow
unsigned int modPow(unsigned int base, unsigned int exp, unsigned int mod) {
    unsigned long long result = 1;
    unsigned long long b = base % mod;
    while (exp > 0) {
        if (exp % 2 == 1) {
            result = (result * b) % mod;
        }
        b = (b * b) % mod;
        exp = exp / 2;
    }
    return (unsigned int)result;
}

// Generate a toy RSA public/private key pair for a farmer wallet
// Because RSA_PHI = 64000 = 2^9 * 5^3, any number not divisible by 2 or 5 has a valid inverse
void generateKeyPair(string ownerName, int walletNumber, unsigned int &pubKey, unsigned int &privKey) {
    unsigned int seed = mash32Number(ownerName + ":" + to_string(walletNumber));
    privKey = (seed % 50000u) + 1001u;

    while (true) {
        // Ensure privKey is coprime to 64000
        while (privKey % 2 == 0 || privKey % 5 == 0) {
            privKey++;
            if (privKey >= RSA_PHI) {
                privKey = 1001u;
            }
        }

        // Find pubKey such that (pubKey * privKey) % RSA_PHI == 1
        pubKey = 0;
        for (unsigned int e = 3; e < RSA_PHI; e++) {
            if (((unsigned long long)e * privKey) % RSA_PHI == 1) {
                pubKey = e;
                break;
            }
        }

        // Make sure publicKey and privateKey are different
        if (pubKey != 0 && pubKey != privKey) {
            break;
        }
        privKey++;
    }
}

// Derive a readable farmer address from their public key
string deriveAddress(unsigned int pubKey, string ownerName) {
    return "SEED-" + mash32(ownerName + "|" + to_string(pubKey));
}

// Build the exact string that gets signed for a transaction
string transactionDataString(Transaction tx) {
    return tx.id + "|" + tx.sender + "|" + tx.receiver + "|" + tx.seedType + "|" +
           to_string(tx.amount) + "|" + to_string(tx.fee) + "|" +
           to_string(tx.timestamp) + "|" + to_string(tx.unlockBlock);
}

// Sign a transaction using the sender's private key
string signTransaction(Transaction tx, unsigned int privKey) {
    unsigned int msgHash = mash32Number(transactionDataString(tx)) % RSA_N;
    unsigned int sig = modPow(msgHash, privKey, RSA_N);
    return to_string(sig);
}

// Verify a transaction signature using ONLY the sender's public key
bool verifyTransactionSignature(Transaction tx, unsigned int pubKey) {
    unsigned int sigNum = 0;
    if (!parseUnsignedInt(tx.signature, sigNum)) {
        return false;
    }
    unsigned int expected = mash32Number(transactionDataString(tx)) % RSA_N;
    unsigned int recovered = modPow(sigNum, pubKey, RSA_N);
    return recovered == expected;
}

// Hash a single transaction (including its signature)
string hashTransaction(Transaction tx) {
    return mash32(transactionDataString(tx) + "|" + tx.signature);
}

// Calculate Merkle Root pairwise using simple fixed-size arrays.
// Odd-count rule: if a level has an odd number of hashes, duplicate the last hash.
string calculateMerkleRoot(Transaction txs[], int count) {
    if (count == 0) {
        return mash32("EMPTY_BLOCK");
    }

    string level[MAX_TX_PER_BLOCK + 1];
    string nextLevel[MAX_TX_PER_BLOCK + 1];

    for (int i = 0; i < count; i++) {
        level[i] = hashTransaction(txs[i]);
    }

    int n = count;
    while (n > 1) {
        // Handle odd number of hashes by duplicating the last hash
        if (n % 2 == 1) {
            level[n] = level[n - 1];
            n++;
        }

        int nextCount = 0;
        for (int i = 0; i < n; i += 2) {
            nextLevel[nextCount] = mash32(level[i] + level[i + 1]);
            nextCount++;
        }

        for (int i = 0; i < nextCount; i++) {
            level[i] = nextLevel[i];
        }
        n = nextCount;
    }

    return level[0];
}

// Calculate a block's own hash from all of its header fields
string calculateBlockHash(Block b) {
    string data = to_string(b.index) + "|" +
                  to_string(b.timestamp) + "|" +
                  b.previousHash + "|" +
                  b.merkleRoot + "|" +
                  to_string(b.nonce) + "|" +
                  to_string(b.difficulty) + "|" +
                  b.genesisData;
    return mash32(data);
}

// Check whether a hash begins with 'difficulty' leading '0' characters
bool meetsDifficulty(string hash, int difficulty) {
    if (difficulty <= 0) {
        return true;
    }
    if (difficulty > (int)hash.length()) {
        return false;
    }
    for (int i = 0; i < difficulty; i++) {
        if (hash[i] != '0') {
            return false;
        }
    }
    return true;
}
