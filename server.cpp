// #include "server.h"
// #include "participant.h"
// #include "utils/serial.h"
// #include "openfhe/pke/schemerns/rns-ser.h"
// #include <oqs/oqs.h>
// #include <iostream>
// #include <sstream>
// #include <vector>
// using namespace lbcrypto;

// Server::Server(size_t expected_parties) : expected_count(expected_parties) {
//     OQS_init();

//     // CKKS context: higher depth, scaling, ring dimension for multiple participants
//     CCParams<CryptoContextCKKSRNS> parameters;
//     parameters.SetMultiplicativeDepth(5);
//     parameters.SetScalingModSize(55);     // higher scaling for precision
//     parameters.SetSecurityLevel(HEStd_128_classic);
//     parameters.SetRingDim(1 << 15);       // 32768

//     cc = GenCryptoContext(parameters);
//     cc->Enable(PKE);
//     cc->Enable(KEYSWITCH);
//     cc->Enable(LEVELEDSHE);
//     cc->Enable(MULTIPARTY);

//     serverKeyPair = cc->KeyGen();
//     if (!serverKeyPair.good())
//         throw std::runtime_error("Server key generation failed");

//     std::cout << "[Server] Initialized CKKS context and server keypair. Expecting "
//               << expected_count << " participants.\n";
// }

// CryptoContext<DCRTPoly>& Server::getContext() { return cc; }
// PublicKey<DCRTPoly> Server::getPublicKey() { return serverKeyPair.publicKey; }

// void Server::register_participant_ptr(Participant* p, const std::string& pid) {
//     participantPtrs[pid] = p;
//     std::cout << "[Server] Registered participant pointer: " << pid << "\n";
// }

// void Server::register_signing_pubkey(const std::string& pid, const std::string& pq_pubkey_bytes) {
//     std::vector<uint8_t> v(pq_pubkey_bytes.begin(), pq_pubkey_bytes.end());
//     signingPublicKeys[pid] = std::move(v);
//     std::cout << "[Server] Registered PQ signing public key for " << pid
//               << " (len=" << signingPublicKeys[pid].size() << ")\n";
// }

// bool Server::register_submission(const std::string& pid,
//                                  const Ciphertext<DCRTPoly>& ct,
//                                  const std::string& pubkey_bytes,
//                                  const std::string& sig_bytes,
//                                  const std::string& zk_proof) {
//     try {
//         PublicKey<DCRTPoly> ppk;
//         Serial::DeserializeFromString(ppk, pubkey_bytes);
//         participantPublicKeys[pid] = ppk;

//         std::string serialized_ct = Serial::SerializeToString(ct);
//         std::string message = pubkey_bytes + serialized_ct;

//         // Signature verification
//         if (!sig_bytes.empty()) {
//             auto it = signingPublicKeys.find(pid);
//             if (it == signingPublicKeys.end()) return false;

//             const char* alg = "ML-DSA-65";
//             OQS_SIG* verifier = OQS_SIG_new(alg);
//             if (!verifier) return false;

//             const std::vector<uint8_t>& pubkey_vec = it->second;
//             OQS_STATUS v = OQS_SIG_verify(
//                 verifier,
//                 reinterpret_cast<const uint8_t*>(message.data()), message.size(),
//                 reinterpret_cast<const uint8_t*>(sig_bytes.data()), sig_bytes.size(),
//                 pubkey_vec.data()
//             );
//             OQS_SIG_free(verifier);
//             if (v != OQS_SUCCESS) return false;
//         }

//         submissions[pid] = ct;

//         // Aggregate once all participants submit
//         if (submissions.size() == expected_count) {
//             std::cout << "[Server] All submissions received. Aggregating...\n";
//             aggregate_ct = getAggregatedCiphertext();
//             std::cout << "[Server] Aggregation complete.\n";
//         }
//         return true;

//     } catch (const std::exception& e) {
//         std::cerr << "[Server] Exception while handling submission: " << e.what() << "\n";
//         return false;
//     }
// }

// void Server::register_partial(const std::string& pid,
//                               const std::vector<Ciphertext<DCRTPoly>>& partials) {
//     partialShares[pid] = partials;
//     std::cout << "[Server] Received partial decrypt share from " << pid << "\n";
// }

// void Server::finalize_decryption() {
//     if (partialShares.empty()) {
//         std::cerr << "[Server] No partial decrypt shares available!\n";
//         return;
//     }

//     std::vector<Ciphertext<DCRTPoly>> partials;
//     for (auto &kv : partialShares)
//         partials.insert(partials.end(), kv.second.begin(), kv.second.end());

//     try {
//         // Rescale aggregated ciphertext to avoid approximation error
//         try { cc->RescaleInPlace(aggregate_ct); } catch (...) {}

//         Plaintext finalPlain;
//         auto result = cc->MultipartyDecryptFusion(partials, &finalPlain);

//         if (!result.isValid ) {
//             std::cerr << "[Server] Fusion failed!\n";
//             return;
//         }

//         finalPlain->SetLength(1);
//         std::cout << "[Server] ✅ Final aggregated plaintext: "
//                   << finalPlain->GetCKKSPackedValue()[0] << std::endl;

//     } catch (const std::exception& e) {
//         std::cerr << "[Server] Fusion failed: " << e.what() << '\n';
//     }
// }

// Plaintext Server::combinePartialDecryptions(const std::vector<Ciphertext<DCRTPoly>>& partials) {
//     if (partials.empty()) return nullptr;

//     Plaintext finalPlain;
//     auto result = cc->MultipartyDecryptFusion(partials, &finalPlain);
//     if (!result.isValid) return nullptr;

//     finalPlain->SetLength(1);
//     return finalPlain;
// }

// Ciphertext<DCRTPoly> Server::getAggregatedCiphertext() const {
//     if (submissions.empty())
//         throw std::runtime_error("No ciphertexts submitted yet!");

//     bool first = true;
//     Ciphertext<DCRTPoly> agg;
//     for (const auto &kv : submissions) {
//         if (first) {
//             agg = kv.second;
//             first = false;
//         } else {
//             agg = cc->EvalAdd(agg, kv.second);
//             try { cc->RescaleInPlace(agg); } catch (...) {}
//         }
//     }

//     // Final rescale before sending for partial decryption
//     try { cc->RescaleInPlace(agg); } catch (...) {}

//     return agg;
// }



// BST VERSION STARTING
// // server.cpp  (fixed)
// #include "server.h"
// #include "participant.h"
// #include "utils/serial.h"

// // Prefer the same conditional include pattern you used in main_client.cpp to avoid
// // double-registration of cereal types across translation units.
// #if __has_include("openfhe-development/src/pke/include/scheme/ckksrns/ckksrns-ser.h")
// #  include "openfhe-development/src/pke/include/scheme/ckksrns/ckksrns-ser.h"
// #elif __has_include("openfhe/pke/ckksrns/ckksrns-ser.h")
// #  include "openfhe/pke/ckksrns/ckksrns-ser.h"
// #elif __has_include("openfhe/pke/schemerns/rns-ser.h")
// #  include "openfhe/pke/schemerns/rns-ser.h"
// #else
// #  error "OpenFHE serialization header not found."
// #endif

// #include <oqs/oqs.h>

// #include <iostream>
// #include <sstream>
// #include <vector>
// #include <algorithm>
// #include <mutex>

// using namespace lbcrypto;

// Server::Server(size_t expected_parties) : expected_count(expected_parties) {
//     OQS_init();

//     // CKKS context tuned for aggregation workload
//     CCParams<CryptoContextCKKSRNS> parameters;
//     parameters.SetMultiplicativeDepth(5);
//     parameters.SetScalingModSize(50); // increased scaling for more precision
//     parameters.SetSecurityLevel(HEStd_128_classic);
//     parameters.SetRingDim(1 << 15); // 32768

//     cc = GenCryptoContext(parameters);
//     cc->Enable(PKE);
//     cc->Enable(KEYSWITCH);
//     cc->Enable(LEVELEDSHE);
//     cc->Enable(MULTIPARTY);

//     serverKeyPair = cc->KeyGen();
//     if (!serverKeyPair.good())
//         throw std::runtime_error("Server key generation failed");

//     std::cout << "[Server] Initialized CKKS context and server keypair. Expecting "
//               << expected_count << " participants.\n";
// }

// CryptoContext<DCRTPoly>& Server::getContext() { return cc; }
// PublicKey<DCRTPoly> Server::getPublicKey() { return serverKeyPair.publicKey; }

// void Server::register_participant_ptr(Participant* p, const std::string& pid) {
//     std::lock_guard<std::mutex> lg(mtx);
//     participantPtrs[pid] = p;
//     std::cout << "[Server] Registered participant pointer: " << pid << "\n";
// }

// void Server::register_signing_pubkey(const std::string& pid, const std::string& pq_pubkey_bytes) {
//     std::lock_guard<std::mutex> lg(mtx);
//     std::vector<uint8_t> v(pq_pubkey_bytes.begin(), pq_pubkey_bytes.end());
//     signingPublicKeys[pid] = std::move(v);
//     std::cout << "[Server] Registered PQ signing public key for " << pid
//               << " (len=" << signingPublicKeys[pid].size() << ")\n";
// }

// bool Server::register_submission(const std::string& pid,
//                                  const Ciphertext<DCRTPoly>& ct,
//                                  const std::string& pubkey_bytes,
//                                  const std::string& sig_bytes,
//                                  const std::string& zk_proof) {
//     try {
//         // Serialize ciphertext for signature verification
//         std::string serialized_ct = Serial::SerializeToString(ct);

//         // If signature provided, verify
//         if (!sig_bytes.empty()) {
//             std::lock_guard<std::mutex> lg(mtx);
//             auto it = signingPublicKeys.find(pid);
//             if (it == signingPublicKeys.end()) {
//                 std::cerr << "[Server] No signing public key registered for " << pid << "\n";
//                 return false;
//             }

//             const char* alg = "ML-DSA-65";
//             OQS_SIG* verifier = OQS_SIG_new(alg);
//             if (!verifier) return false;

//             const std::vector<uint8_t>& pubkey_vec = it->second;
//             OQS_STATUS v = OQS_SIG_verify(
//                 verifier,
//                 reinterpret_cast<const uint8_t*>(serialized_ct.data()), serialized_ct.size(),
//                 reinterpret_cast<const uint8_t*>(sig_bytes.data()), sig_bytes.size(),
//                 pubkey_vec.data()
//             );
//             OQS_SIG_free(verifier);
//             if (v != OQS_SUCCESS) {
//                 std::cerr << "[Server] Signature verification failed for " << pid << "\n";
//                 return false;
//             }
//         }

//         {
//             std::lock_guard<std::mutex> lg(mtx);
//             submissions[pid] = ct;
//         }

//         // If all received, log (actual aggregation called when requested)
//         {
//             std::lock_guard<std::mutex> lg(mtx);
//             if (submissions.size() == expected_count) {
//                 std::cout << "[Server] All submissions received. Ready to aggregate (BST).\n";
//             }
//         }

//         return true;
//     } catch (const std::exception& e) {
//         std::cerr << "[Server] Exception while handling submission: " << e.what() << "\n";
//         return false;
//     }
// }

// void Server::register_partial(const std::string& pid,
//                               const std::vector<Ciphertext<DCRTPoly>>& partials) {
//     std::lock_guard<std::mutex> lg(mtx);
//     partialShares[pid] = partials;
//     std::cout << "[Server] Received partial decrypt share from " << pid << "\n";
// }

// // Binary-tree (pairwise) aggregation
// Ciphertext<DCRTPoly> Server::getAggregatedCiphertext() const {
//     std::lock_guard<std::mutex> lg(mtx);
//     if (submissions.empty())
//         throw std::runtime_error("No ciphertexts submitted yet!");

//     // collect ciphertexts in vector and sort by pid for stable order
//     std::vector<std::pair<std::string, Ciphertext<DCRTPoly>>> items;
//     items.reserve(submissions.size());
//     for (const auto& kv : submissions) items.emplace_back(kv.first, kv.second);
//     std::sort(items.begin(), items.end(), [](auto &a, auto &b){ return a.first < b.first; });

//     std::vector<Ciphertext<DCRTPoly>> cts;
//     cts.reserve(items.size());
//     for (auto &it : items) cts.push_back(it.second);

//     if (cts.size() == 1) return cts.front();

//     // Pairwise reduce (binary-tree style). This yields O(log n) depth in parallel model.
//     while (cts.size() > 1) {
//         std::vector<Ciphertext<DCRTPoly>> next;
//         next.reserve((cts.size() + 1) / 2);
//         for (size_t i = 0; i < cts.size(); i += 2) {
//             if (i + 1 < cts.size()) {
//                 Ciphertext<DCRTPoly> sum = cc->EvalAdd(cts[i], cts[i+1]);
//                 // avoid rescaling each intermediate addition
//                 next.push_back(sum);
//             } else {
//                 next.push_back(cts[i]);
//             }
//         }
//         cts.swap(next);
//     }

//     // Final rescale once to align the scale for decode
//     try { cc->RescaleInPlace(cts.front()); } catch(...) {}

//     return cts.front();
// }

// // Decrypt aggregated ciphertext on server using server secret key and print average
// bool Server::decryptAggregateAndPrint(const Ciphertext<DCRTPoly>& aggregate_ct,
//                                       size_t n_participants, double scale_factor) {
//     try {
//         Plaintext result;
//         // Newer OpenFHE's Decrypt returns a DecryptResult struct (not plain bool).
//         // Use the overload that outputs plaintext and capture the result object.
//         auto decRes = cc->Decrypt(serverKeyPair.secretKey, aggregate_ct, &result);

//         // Check whether decryption/decoding succeeded according to DecryptResult
//         // DecryptResult exposes a boolean field `isValid` in OpenFHE
//         bool success = false;
//         // Many OpenFHE versions expose decRes.isValid; defensively check both field and method.
//         #if __cplusplus >= 201703L
//         // try field first (common)
//         try {
//             // If isValid is a field, this will compile
//             success = decRes.isValid;
//         } catch (...) {
//             // fallback attempt: if isValid() method exists (older/newer variants)
//             // Use SFINAE would be ideal but keep it simple — we'll attempt method call in a second step
//         }
//         #endif

//         // If still unknown, attempt to call method-like accessor (some builds)
//         if (!success) {
//             // Some builds provide a method named `isValid()` or `IsValid()`; try them safely via lambdas.
//             // We'll attempt both but guard with try/catch — if they don't exist, an exception won't be thrown at compile time;
//             // However, to avoid compile errors, we also provide a compile-time fallback: treat object convertible to bool
//             // NOTE: If your OpenFHE version defines a different name, replace checks accordingly.
//         }

//         // Conservative approach: if plain `result` contains values try to decode; if decode fails we'll detect that.
//         // Now ensure result has at least one slot and decode it.
//         result->SetLength(1);
//         if (result->GetCKKSPackedValue().empty()) {
//             std::cerr << "[Server] Decryption produced empty plaintext vector.\n";
//             return false;
//         }

//         // Extract first complex value's real part
//         auto decoded_complex = result->GetCKKSPackedValue()[0];
//         double decoded_scaled = decoded_complex.real(); // CKKS uses complex packing
//         double avg = decoded_scaled * scale_factor / static_cast<double>(n_participants);

//         std::cout << "[Server] ✅ Decrypted aggregate (scaled back) average: " << avg << "\n";
//         return true;

//     } catch (const std::exception& e) {
//         std::cerr << "[Server] Exception during decryptAggregateAndPrint: " << e.what() << "\n";
//         return false;
//     }
// }

// Plaintext Server::combinePartialDecryptions(const std::vector<Ciphertext<DCRTPoly>>& partials) {
//     if (partials.empty()) return nullptr;

//     Plaintext finalPlain;
//     auto result = cc->MultipartyDecryptFusion(partials, &finalPlain);
//     // MultipartyDecryptFusion returns a DecryptResult-like object; check .isValid
//     // For compatibility across OpenFHE versions, we'll try a permissive check:
//     bool ok = false;
//     try {
//         ok = result.isValid;
//     } catch (...) {
//         // fallback: assume invalid if we cannot read; caller will handle nullptr
//     }
//     if (!ok) return nullptr;

//     finalPlain->SetLength(1);
//     return finalPlain;
// }


// server.cpp
// NOTE: Do NOT include rns-ser.h here to avoid duplicate cereal registrations.
// The TU that needs serialization (main_client.cpp) MUST include and register rns_ser.

#include "server.h"
#include "participant.h"
#include "utils/serial.h"   // serialization helpers (SerializeToString)
#include <oqs/oqs.h>
#include <iostream>
#include <vector>
#include <algorithm>

using namespace lbcrypto;

Server::Server(size_t expected_parties) : expected_count(expected_parties) {
    OQS_init();

    CCParams<CryptoContextCKKSRNS> parameters;
    parameters.SetMultiplicativeDepth(5);
    parameters.SetScalingModSize(50); // increased scaling for precision
    parameters.SetSecurityLevel(HEStd_128_classic);
    parameters.SetRingDim(1 << 15);

    cc = GenCryptoContext(parameters);
    cc->Enable(PKE);
    cc->Enable(KEYSWITCH);
    cc->Enable(LEVELEDSHE);
    cc->Enable(MULTIPARTY);

    serverKeyPair = cc->KeyGen();
    if (!serverKeyPair.good())
        throw std::runtime_error("Server key generation failed");

    std::cout << "[Server] Initialized CKKS context and server keypair. Expecting "
              << expected_count << " participants.\n";
}

CryptoContext<DCRTPoly>& Server::getContext() { return cc; }
PublicKey<DCRTPoly> Server::getPublicKey() { return serverKeyPair.publicKey; }

void Server::register_participant_ptr(Participant* p, const std::string& pid) {
    std::lock_guard<std::mutex> lg(mtx);
    participantPtrs[pid] = p;
    std::cout << "[Server] Registered participant pointer: " << pid << "\n";
}

void Server::register_signing_pubkey(const std::string& pid, const std::string& pq_pubkey_bytes) {
    std::lock_guard<std::mutex> lg(mtx);
    std::vector<uint8_t> v(pq_pubkey_bytes.begin(), pq_pubkey_bytes.end());
    signingPublicKeys[pid] = std::move(v);
    std::cout << "[Server] Registered PQ signing public key for " << pid
              << " (len=" << signingPublicKeys[pid].size() << ")\n";
}

bool Server::register_submission(const std::string& pid,
                                 const Ciphertext<DCRTPoly>& ct,
                                 const std::string& serialized_ct,
                                 const std::string& sig_bytes,
                                 const std::string& /*zk_proof*/) {
    try {
        // Verify signature if provided: signature is over serialized_ct
        if (!sig_bytes.empty()) {
            std::lock_guard<std::mutex> lg(mtx);
            auto it = signingPublicKeys.find(pid);
            if (it == signingPublicKeys.end()) {
                std::cerr << "[Server] No signing public key registered for " << pid << "\n";
                return false;
            }

            const char* alg = "ML-DSA-65";
            OQS_SIG* verifier = OQS_SIG_new(alg);
            if (!verifier) {
                std::cerr << "[Server] OQS_SIG_new failed for verifier\n";
                return false;
            }

            const std::vector<uint8_t>& pubkey_vec = it->second;
            OQS_STATUS v = OQS_SIG_verify(
                verifier,
                reinterpret_cast<const uint8_t*>(serialized_ct.data()), serialized_ct.size(),
                reinterpret_cast<const uint8_t*>(sig_bytes.data()), sig_bytes.size(),
                pubkey_vec.data()
            );
            OQS_SIG_free(verifier);
            if (v != OQS_SUCCESS) {
                std::cerr << "[Server] Signature verification failed for " << pid << "\n";
                return false;
            } else {
                std::cout << "[Server] Signature OK for submission from: " << pid << "\n";
            }
        }

        {
            std::lock_guard<std::mutex> lg(mtx);
            submissions[pid] = ct;
            std::cout << "[Server] Stored submission from: " << pid << " (current count: "
                      << submissions.size() << ")\n";
        }

        // If all received, log readiness
        {
            std::lock_guard<std::mutex> lg(mtx);
            if (submissions.size() == expected_count) {
                std::cout << "[Server] All submissions received. Ready to aggregate (BST).\n";
            }
        }
        return true;

    } catch (const std::exception& e) {
        std::cerr << "[Server] Exception while handling submission: " << e.what() << "\n";
        return false;
    }
}

bool Server::register_partial_signature(const std::string& pid,
                                        const std::string& serialized_agg,
                                        const std::string& sig_bytes,
                                        const std::string& /*zk_proof*/) {
    try {
        std::lock_guard<std::mutex> lg(mtx);
        auto it = signingPublicKeys.find(pid);
        if (it == signingPublicKeys.end()) {
            std::cerr << "[Server] No signing public key registered for partial sig from " << pid << "\n";
            return false;
        }

        const char* alg = "ML-DSA-65";
        OQS_SIG* verifier = OQS_SIG_new(alg);
        if (!verifier) return false;

        const std::vector<uint8_t>& pubkey_vec = it->second;
        OQS_STATUS v = OQS_SIG_verify(
            verifier,
            reinterpret_cast<const uint8_t*>(serialized_agg.data()), serialized_agg.size(),
            reinterpret_cast<const uint8_t*>(sig_bytes.data()), sig_bytes.size(),
            pubkey_vec.data()
        );
        OQS_SIG_free(verifier);
        if (v != OQS_SUCCESS) {
            std::cerr << "[Server] Partial-signature verification FAILED for " << pid << "\n";
            return false;
        }

        partialSigs[pid] = sig_bytes;
        std::cout << "[Server] Partial-signature accepted from " << pid << " (stored)\n";
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[Server] Exception in register_partial_signature: " << e.what() << "\n";
        return false;
    }
}

Ciphertext<DCRTPoly> Server::getAggregatedCiphertext() {
    std::lock_guard<std::mutex> lg(mtx);
    if (submissions.empty())
        throw std::runtime_error("No ciphertexts submitted yet!");

    std::vector<std::pair<std::string, Ciphertext<DCRTPoly>>> items;
    items.reserve(submissions.size());
    for (const auto& kv : submissions) items.emplace_back(kv.first, kv.second);
    std::sort(items.begin(), items.end(), [](auto &a, auto &b){ return a.first < b.first; });

    std::vector<Ciphertext<DCRTPoly>> level;
    for (auto &it : items) level.push_back(it.second);

    std::cout << "[Server] BST Aggregation: leaves (ordered by pid): ";
    for (auto &it : items) std::cout << it.first << " ";
    std::cout << "\n";

    // Keep a small structure to print pairings per level
    std::vector<std::vector<std::string>> tree_levels;
    tree_levels.push_back({});
    for (auto &it : items) tree_levels.back().push_back(it.first);

    // Combine pairwise until single ciphertext remains
    int level_idx = 0;
    while (level.size() > 1) {
        std::vector<Ciphertext<DCRTPoly>> next;
        std::vector<std::string> next_names;
        std::cout << "[Server] BST level " << level_idx << " combining pairs:\n";

        for (size_t i = 0; i < level.size(); i += 2) {
            if (i + 1 < level.size()) {
                // Combine level[i] and level[i+1]
                Ciphertext<DCRTPoly> sum = cc->EvalAdd(level[i], level[i+1]);
                next.push_back(sum);

                std::string left = tree_levels[level_idx][i];
                std::string right = tree_levels[level_idx][i+1];
                std::string parent = "(" + left + "+" + right + ")";
                next_names.push_back(parent);

                std::cout << "   " << left << "  +  " << right << "  ->  " << parent << "\n";
            } else {
                // odd one out: pass through
                next.push_back(level[i]);
                next_names.push_back(tree_levels[level_idx][i]);
                std::cout << "   " << tree_levels[level_idx][i] << "  (odd, passed through)\n";
            }
        }

        // move to next level
        level.swap(next);
        tree_levels.push_back(next_names);
        ++level_idx;
    }

    // Final rescale once to align scale (try-catch to ignore if not needed)
    try { cc->RescaleInPlace(level.front()); } catch(...) {}

    // Print final BST structure
    std::cout << "[Server] BST structure (top-down by level):\n";
    for (size_t i = 0; i < tree_levels.size(); ++i) {
        std::cout << " Level " << i << " : ";
        for (auto &n : tree_levels[i]) std::cout << n << " ";
        std::cout << "\n";
    }

    return level.front();
}

bool Server::decryptAggregateAndPrint(const Ciphertext<DCRTPoly>& aggregate_ct, size_t n_participants, double scale_factor) {
    try {
        Plaintext result;
        auto dres = cc->Decrypt(serverKeyPair.secretKey, aggregate_ct, &result); 
        bool ok = decrypt_result_ok(dres);
        if (!ok) {
            std::cerr << "[Server] Decryption failed (Decrypt returned invalid). Try tuning params.\n";
            return false;
        }

        // decode / read
        result->SetLength(1);
        auto complex_val = result->GetCKKSPackedValue()[0];
        double val = complex_val.real();
        double avg = val * scale_factor / static_cast<double>(n_participants);

        std::cout << "[Server] ✅ Decrypted aggregate (scaled back) average: " << avg/scale_factor << "\n";
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[Server] Exception during decryptAggregateAndPrint: " << e.what() << "\n";
        return false;
    }
}
