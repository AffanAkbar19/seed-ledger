#include "types.h"
#include "crypto.h"
#include "chain.h"
#include "storage.h"
#include <iostream>

// Safe integer input helper (never loops forever if user types letters)
int readInt(string prompt) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value) {
            cin.ignore(10000, '\n');
            return value;
        }
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Invalid number. Please enter a valid integer.\n";
    }
}

// Read a full line of text (allows spaces in farmer names and seed types)
string readText(string prompt) {
    string text;
    cout << prompt;
    getline(cin, text);
    return text;
}

// Helper to pick a wallet by number from the list (or enter a custom address)
string pickWalletAddress(Wallet wallets[], int walletCount, string roleLabel) {
    cout << "\nAvailable Farmer Wallets:\n";
    for (int i = 0; i < walletCount; i++) {
        cout << "  " << (i + 1) << ". " << wallets[i].ownerName
             << " (" << wallets[i].address << ") - Balance: "
             << wallets[i].balance << " seeds\n";
    }
    cout << "  0. Enter custom address manually\n";

    int pick = readInt("Select " + roleLabel + " (0-" + to_string(walletCount) + "): ");
    if (pick >= 1 && pick <= walletCount) {
        return wallets[pick - 1].address;
    }
    return readText("Enter " + roleLabel + " address: ");
}

void runExplorerMenu(Blockchain &chain, Wallet wallets[], int walletCount, Mempool &mempool) {
    while (true) {
        cout << "\n----- CHAIN EXPLORER -----\n";
        cout << "1. Block List\n";
        cout << "2. Block Details\n";
        cout << "3. Wallet Balances\n";
        cout << "4. Transaction History & Mempool\n";
        cout << "0. Back to Main Menu\n";

        int choice = readInt("Explorer choice: ");
        if (choice == 1) {
            showBlockList(chain);
        } else if (choice == 2) {
            int idx = readInt("Enter Block index (0 to " + to_string(chain.length - 1) + "): ");
            showBlockDetails(chain, idx);
        } else if (choice == 3) {
            showWallets(wallets, walletCount, mempool);
        } else if (choice == 4) {
            showTransactionHistory(chain, mempool);
        } else if (choice == 0) {
            break;
        } else {
            cout << "Invalid choice.\n";
        }
    }
}

int main() {
    Blockchain chain;
    Mempool mempool;
    Stats stats;
    Wallet wallets[MAX_WALLETS];
    int walletCount = 0;
    int txCounter = 0;

    // Start fresh with Block 0 (Genesis Block)
    initBlockchain(chain, mempool, stats);

    cout << "==============================================\n";
    cout << "       THE SEED LEDGER (CS-110 Phase 02)\n";
    cout << "   Heirloom Seed Blockchain Simulator in C++\n";
    cout << "   Twist: Time-Locked Until Harvest Cycle\n";
    cout << "==============================================\n";
    cout << "Genesis Block #0 created! Hash: " << chain.genesis->hash << "\n";

    while (true) {
        cout << "\n================ MAIN MENU ================\n";
        cout << " 1. Create Farmer Wallet\n";
        cout << " 2. Create Seed Trade (Transaction)\n";
        cout << " 3. Mine New Block (Proof-of-Work)\n";
        cout << " 4. Chain Explorer (Blocks / Wallets / History)\n";
        cout << " 5. Verify Entire Blockchain\n";
        cout << " 6. Tamper & Attack Demonstration\n";
        cout << " 7. MASH-32 Hash Avalanche Demo\n";
        cout << " 8. Save Ledger to File\n";
        cout << " 9. Load Ledger from File\n";
        cout << "10. View Statistics & Summary Report\n";
        cout << " 0. Exit\n";
        cout << "===========================================\n";

        int choice = readInt("Enter choice: ");

        if (choice == 1) {
            string name = readText("Enter farmer name: ");
            createWallet(wallets, walletCount, name);
        } else if (choice == 2) {
            if (walletCount < 2) {
                cout << "Create at least 2 farmer wallets before making a trade.\n";
            } else {
                string sender   = pickWalletAddress(wallets, walletCount, "Sender");
                string receiver = pickWalletAddress(wallets, walletCount, "Receiver");
                string seedType = readText("Enter seed type (e.g. Heirloom Tomato): ");
                int amount      = readInt("Enter seed packet amount: ");
                int fee         = readInt("Enter miner fee (0 or more): ");
                cout << "(Current next block is Block " << chain.length
                     << ". Enter 0 for immediate, or a future block # to lock until harvest.)\n";
                int unlockBlock = readInt("Enter harvest unlock block: ");

                createTransaction(wallets, walletCount, mempool, chain, stats,
                                  sender, receiver, seedType, amount, fee,
                                  unlockBlock, txCounter);
            }
        } else if (choice == 3) {
            if (walletCount == 0) {
                cout << "Create at least 1 farmer wallet to receive the mining reward.\n";
            } else {
                string miner = pickWalletAddress(wallets, walletCount, "Miner");
                mineBlock(chain, mempool, wallets, walletCount, stats, miner, txCounter);
            }
        } else if (choice == 4) {
            runExplorerMenu(chain, wallets, walletCount, mempool);
        } else if (choice == 5) {
            cout << "\n===== VERIFYING THE SEED LEDGER =====\n";
            verifyChain(chain, wallets, walletCount);
        } else if (choice == 6) {
            runTamperDemo(chain, wallets, walletCount);
        } else if (choice == 7) {
            runAvalancheDemo();
        } else if (choice == 8) {
            string filename = readText("Enter filename to save (press Enter for seed_ledger.txt): ");
            if (filename.length() == 0) filename = "seed_ledger.txt";
            saveLedger(filename, chain, wallets, walletCount, mempool, stats, txCounter);
        } else if (choice == 9) {
            string filename = readText("Enter filename to load (press Enter for seed_ledger.txt): ");
            if (filename.length() == 0) filename = "seed_ledger.txt";
            loadLedger(filename, chain, wallets, walletCount, mempool, stats, txCounter);
        } else if (choice == 10) {
            showStatisticsReport(chain, wallets, walletCount, stats);
        } else if (choice == 0) {
            showStatisticsReport(chain, wallets, walletCount, stats);
            freeBlockchain(chain);
            cout << "All dynamically allocated blocks freed. Goodbye!\n";
            break;
        } else {
            cout << "Invalid choice. Please choose between 0 and 10.\n";
        }
    }

    return 0;
}
