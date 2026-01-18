// #include <iostream>
// #include <vector>
// #include <memory>
// #include <thread>
// #include <random>
// #include <chrono>
// #include <numeric>
// #define CEREAL_REGISTER_TYPE_FOR_OPENFHE
// #include "openfhe.h"

// #if __has_include("openfhe-development/src/pke/include/scheme/ckksrns/ckksrns-ser.h")
// #  include "openfhe-development/src/pke/include/scheme/ckksrns/ckksrns-ser.h"
// #elif __has_include("openfhe/pke/ckksrns/ckksrns-ser.h")
// #  include "openfhe/pke/ckksrns/ckksrns-ser.h"
// #elif __has_include("openfhe/pke/schemerns/rns-ser.h")
// #  include "openfhe/pke/schemerns/rns-ser.h"
// #else
// #  error "OpenFHE serialization header not found."
// #endif

// #include "server.h"
// #include "participant.h"

// CEREAL_REGISTER_DYNAMIC_INIT(rns_ser)

// int main(int argc, char** argv) {
//     try {
//         size_t N = 3;
//         if (argc > 1)
//             N = std::stoul(argv[1]);

//         const double scale_factor = 10000.0;  // scale salaries down to avoid CKKS approximation issues

//         // --- Round 0: Initialization ---
//         Server server(N);
//         auto serverPubKey = server.getPublicKey();
//         auto& cc = server.getContext();

//         std::vector<std::unique_ptr<Participant>> participants;
//         participants.reserve(N);

//         std::mt19937_64 rng(
//             static_cast<uint64_t>(std::chrono::system_clock::now().time_since_epoch().count()));
//         std::uniform_real_distribution<double> dist(40000.0, 120000.0);

//         for (size_t i = 0; i < N; ++i) {
//             std::string pid = "P" + std::to_string(i + 1);
//             double salary = dist(rng);

//             // scale down to avoid CKKS decryption errors
//             double salary_scaled = salary / scale_factor;

//             auto p = std::make_unique<Participant>(pid, salary_scaled, cc);
//             p->setServerPublicKey(serverPubKey);
//             server.register_participant_ptr(p.get(), pid);
//             participants.push_back(std::move(p));
//         }

//         // --- Round 1: Submission Phase ---
//         std::vector<std::thread> threads;
//         for (size_t i = 0; i < N; ++i) {
//             threads.emplace_back([p = participants[i].get(), &server]() {
//                 bool ok = p->encrypt_and_submit(server);
//                 if (!ok)
//                     std::cerr << "[Client] Submission failed for " << p->id() << "\n";
//             });
//         }
//         for (auto& t : threads)
//             t.join();

//         std::cout << "[Main] All submissions done.\n";

//         // -------------------- Round 2: Partial Decryption Phase --------------------
//         std::cout << "\n[Main] Starting Round 2: Partial Decryption Phase...\n";

//         // 1. Coordinator broadcasts aggregated ciphertext
//         auto cSum = server.getAggregatedCiphertext();
//         if (!cSum) {
//             std::cerr << "[Main] No aggregated ciphertext available.\n";
//             return 1;
//         }

//         // 2. Each participant computes partial decryption
//         std::vector<Ciphertext<DCRTPoly>> partialShares;
//         for (auto& p : participants) {
//             auto share = p->computePartialDecryption(cSum);
//             if (share)
//                 partialShares.push_back(share);
//             else
//                 std::cerr << "[Main] " << p->id() << " failed to compute partial share.\n";
//         }

//         // 3. Server fuses all partial decryptions to reveal plaintext
//         auto finalPlain = server.combinePartialDecryptions(partialShares);
//         if (finalPlain) {
//             finalPlain->SetLength(1);
//             auto decoded_complex = finalPlain->GetCKKSPackedValue()[0];
//             double decoded_scaled = decoded_complex.real(); // take real part
//             double avg_salary = decoded_scaled * scale_factor; // scale back

//             std::cout << "[Server] ✅ Final decrypted aggregate value (scaled back): " << avg_salary << "\n";

//             // Extract all values and compute average for verification
//             auto decoded_vec = finalPlain->GetCKKSPackedValue();
//             double sum = 0.0;
//             for (const auto& val : decoded_vec)
//                 sum += val.real();
//             double avg = sum / participants.size() * scale_factor;
//             std::cout << "[Server] Average value (final result): " << avg << "\n";
//         } else {
//             std::cout << "[Server] ❌ Failed to reconstruct final plaintext.\n";
//         }

//         std::cout << "[Main] Protocol complete.\n";
//     }
//     catch (const std::exception& e) {
//         std::cerr << "[Fatal] Exception in main: " << e.what() << std::endl;
//         return 1;
//     }
//     return 0;
// }

// BST VERSTION STARTED
// #include <iostream>
// #include <vector>
// #include <memory>
// #include <thread>
// #include <random>
// #include <chrono>

// #include "server.h"
// #include "participant.h"

// int main(int argc, char** argv) {
//     try {
//         size_t N = 3;
//         if (argc > 1) N = std::stoul(argv[1]);

//         // scale factor used when participants place values into ciphertext
//         const double scale_factor = 10000.0;

//         Server server(N);
//         auto& cc = server.getContext();
//         auto serverPub = server.getPublicKey();

//         std::vector<std::unique_ptr<Participant>> participants;
//         participants.reserve(N);

//         std::mt19937_64 rng(static_cast<uint64_t>(std::chrono::system_clock::now().time_since_epoch().count()));
//         std::uniform_real_distribution<double> dist(40000.0, 120000.0);

//         for (size_t i = 0; i < N; ++i) {
//             std::string pid = "P" + std::to_string(i+1);
//             double salary = dist(rng);
//             double salary_scaled = salary / scale_factor;

//             auto p = std::make_unique<Participant>(pid, salary_scaled, cc);
//             p->setServerPublicKey(serverPub);
//             server.register_participant_ptr(p.get(), pid);
//             participants.push_back(std::move(p));
//         }

//         // Submission phase (concurrent)
//         std::vector<std::thread> threads;
//         for (size_t i = 0; i < N; ++i) {
//             threads.emplace_back([p = participants[i].get(), &server]() {
//                 bool ok = p->encrypt_and_submit(server);
//                 if (!ok) std::cerr << "[Main] Submission failed for " << p->id() << "\n";
//             });
//         }
//         for (auto &t : threads) t.join();

//         std::cout << "[Main] All submissions done.\n";

//         // Aggregation (BST)
//         auto aggregate_ct = server.getAggregatedCiphertext();

//         // Decrypt & print average
//         bool ok = server.decryptAggregateAndPrint(aggregate_ct, N, scale_factor);
//         if (!ok) {
//             std::cerr << "[Main] Failed to decrypt aggregate\n";
//             return 1;
//         }

//         std::cout << "[Main] Protocol complete.\n";
//         return 0;
//     } catch (const std::exception& e) {
//         std::cerr << "[Fatal] Exception in main: " << e.what() << std::endl;
//         return 1;
//     }
// }


#include <iostream>
#include <vector>
#include <memory>
#include <thread>
#include <random>
#include <chrono>
#include <numeric>
#include "lattice/hal/lat-backend.h"   // ye DCRTPoly define karta hai
#include "openfhe.h"
#define CEREAL_REGISTER_TYPE_FOR_OPENFHE
#include "openfhe.h"
#include "lattice/hal/lat-backend.h"
#if __has_include("openfhe-development/src/pke/include/scheme/ckksrns/ckksrns-ser.h")
#  include "openfhe-development/src/pke/include/scheme/ckksrns/ckksrns-ser.h"
#elif __has_include("openfhe/pke/ckksrns/ckksrns-ser.h")
#  include "openfhe/pke/ckksrns/ckksrns-ser.h"
#elif __has_include("openfhe/pke/schemerns/rns-ser.h")
#  include "openfhe/pke/schemerns/rns-ser.h"
#else
#  error "OpenFHE serialization header not found."
#endif

#include "server.h"
#include "participant.h"

CEREAL_REGISTER_DYNAMIC_INIT(rns_ser)

int main(int argc, char** argv) {
    try {
        size_t N = 10;
        if (argc > 1) N = std::stoul(argv[1]);
        const double scale_factor = 10000.0;
        // --- Round 0: Init ---
        Server server(N);
        auto serverPubKey = server.getPublicKey();
        auto& cc = server.getContext();
        std::vector<std::unique_ptr<Participant>> participants;
        participants.reserve(N);
        std::mt19937_64 rng(static_cast<uint64_t>(
            std::chrono::system_clock::now().time_since_epoch().count()));
        std::uniform_real_distribution<double> dist(40000.0, 120000.0);
        for (size_t i = 0; i < N; ++i) {
            std::string pid = "P" + std::to_string(i + 1);
            double salary = dist(rng);
            double salary_scaled = salary / scale_factor;
            auto p = std::make_unique<Participant>(pid, salary_scaled, cc);
            p->setServerPublicKey(serverPubKey);
            server.register_participant_ptr(p.get(), pid);
            participants.push_back(std::move(p));
        }
        // --- Round 1: Submission Phase ---
        std::vector<std::thread> threads;
        for (size_t i = 0; i < N; ++i) {
            threads.emplace_back([p = participants[i].get(), &server]() {
                bool ok = p->encrypt_and_submit(server);
                if (!ok) std::cerr << "[Main] Submission failed for " << p->id() << "\n";
            });
        }
        for (auto &t : threads) t.join();
        std::cout << "[Main] All submissions done.\n";
        // --- Round 2: Aggregation (BST) ---
        auto aggregate_ct = server.getAggregatedCiphertext();

        // Serialize aggregate here (we do serialization only in this TU to avoid cereal re-registration issues)
        std::string serialized_agg = Serial::SerializeToString(aggregate_ct);
        std::cout << "[Main] Serialized aggregated ciphertext size: " << serialized_agg.size() << " bytes\n";

        // Broadcast serialized aggregate to participants; they sign it (simulate partial-decryption signing)
        std::cout << "\n[Main] Broadcasting aggregated ciphertext to participants for partial-signing...\n";
        for (auto &p : participants) {
            std::string sig = p->sign_serialized_aggregate(serialized_agg);
            if (sig.empty()) {
                std::cerr << "[Main] Participant " << p->id() << " failed to produce partial signature\n";
                continue;
            }
            bool ok = server.register_partial_signature(p->id(), serialized_agg, sig, "");
            if (!ok) {
                std::cerr << "[Main] Server rejected partial signature from " << p->id() << "\n";
            }
        }

        // --- Final: server decrypts aggregate and prints average ---
        bool ok = server.decryptAggregateAndPrint(aggregate_ct, N, scale_factor);
        if (!ok) {
            std::cerr << "[Main] Server failed to decrypt aggregate\n";
        }
        std::cout << "[Main] Protocol complete.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "[Fatal] Exception in main: " << e.what() << std::endl;
        return 1;
    }
}