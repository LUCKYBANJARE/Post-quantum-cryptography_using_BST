// // server.h
// #pragma once
// #include "openfhe.h"
// #include <string>
// #include <unordered_map>
// #include <vector>
// #include <oqs/oqs.h>
// using namespace lbcrypto;
// class Participant; // forward
// class Server {
// public:
//     explicit Server(size_t expected_parties);
//     // Accessors
//     CryptoContext<DCRTPoly>& getContext();
//     PublicKey<DCRTPoly> getPublicKey();
    
//     // Register a participant's PQ signing public key (raw bytes)
//     void register_signing_pubkey(const std::string& pid, const std::string& pq_pubkey_bytes);

//     // Register a pointer for callbacks (optional, used for demo in-memory)
//     void register_participant_ptr(Participant* p, const std::string& pid);

//     // Participant submits ciphertext + serialized public key + signature + zkproof
//     // pubkey_bytes should be a string produced by Serial::SerializeToString(publicKey)
//     bool register_submission(const std::string& pid,
//                              const Ciphertext<DCRTPoly>& ct,
//                              const std::string& pubkey_bytes,
//                              const std::string& sig_bytes,
//                              const std::string& zk_proof = "");

//     // Aggregation helpers
//     Ciphertext<DCRTPoly> get_aggregate_ct();

//     // (stage 1) store partials - kept for forward compatibility
//     void register_partial(const std::string& pid,
//                           const std::vector<Ciphertext<DCRTPoly>>& partials);

//     // finalize (for later)
//     void finalize_decryption();
//     Plaintext combinePartialDecryptions(const std::vector<Ciphertext<DCRTPoly>>& partials);
//     public:
//     // Existing methods...
//     Ciphertext<DCRTPoly> getAggregatedCiphertext() const;


// private:
//     size_t expected_count;
//     CryptoContext<DCRTPoly> cc;
//     KeyPair<DCRTPoly> serverKeyPair;
//     std::unordered_map<std::string, Ciphertext<DCRTPoly>> submissions;
//     std::unordered_map<std::string, std::vector<Ciphertext<DCRTPoly>>> partialShares;
//     std::unordered_map<std::string, PublicKey<DCRTPoly>> participantPublicKeys;
//     std::unordered_map<std::string, Participant*> participantPtrs;
//     // std::unordered_map<std::string, std::vector<uint8_t>> participantPQKeys;
//     std::unordered_map<std::string, std::vector<uint8_t>> signingPublicKeys;
//     Ciphertext<DCRTPoly> aggregate_ct;
// };



// BST VERSION STARTING
// #pragma once
// #include "openfhe.h"
// #include <string>
// #include <unordered_map>
// #include <vector>
// #include <oqs/oqs.h>
// #include <mutex>

// using namespace lbcrypto;

// class Participant; // forward

// class Server {
// public:
//     explicit Server(size_t expected_parties);

//     // Accessors
//     CryptoContext<DCRTPoly>& getContext();
//     PublicKey<DCRTPoly> getPublicKey();

//     // Participant registration
//     void register_participant_ptr(Participant* p, const std::string& pid);

//     // Register PQ signing public key bytes (raw)
//     void register_signing_pubkey(const std::string& pid, const std::string& pq_pubkey_bytes);

//     // Participant submits ciphertext + signature + zkproof (zk_proof optional)
//     bool register_submission(const std::string& pid,
//                              const Ciphertext<DCRTPoly>& ct,
//                              const std::string& pubkey_bytes,
//                              const std::string& sig_bytes,
//                              const std::string& zk_proof = "");

//     // Aggregate stored submissions using BST pairwise reduction
//     Ciphertext<DCRTPoly> getAggregatedCiphertext() const;

//     // Decrypt aggregated ciphertext using server secret key and print average
//     // (server holds secretKey in serverKeyPair)
//     bool decryptAggregateAndPrint(const Ciphertext<DCRTPoly>& aggregate_ct, size_t n_participants, double scale_factor);

//     // partial-decryption placeholders (for future threshold implementation)
//     void register_partial(const std::string& pid,
//                           const std::vector<Ciphertext<DCRTPoly>>& partials);
    
//     Plaintext combinePartialDecryptions(
//         const std::vector<Ciphertext<DCRTPoly>>& partialDecryptions
//     );
     
// private:
//     size_t expected_count;
//     CryptoContext<DCRTPoly> cc;
//     KeyPair<DCRTPoly> serverKeyPair;

//     // submissions: pid -> ciphertext
//     std::unordered_map<std::string, Ciphertext<DCRTPoly>> submissions;
//     std::unordered_map<std::string, std::vector<Ciphertext<DCRTPoly>>> partialShares;
//     std::unordered_map<std::string, std::vector<uint8_t>> signingPublicKeys;
//     std::unordered_map<std::string, Participant*> participantPtrs;

//     // sync
//     mutable std::mutex mtx;
// };

#pragma once

#include "openfhe.h"
#include <string>
#include <unordered_map>
#include <vector>
#include <mutex>

using namespace lbcrypto;

class Participant;

class Server {
public:
    explicit Server(size_t expected_parties);

    // Context / public key
    CryptoContext<DCRTPoly>& getContext();
    PublicKey<DCRTPoly> getPublicKey();

    // participants register their PQ signing public key bytes (raw)
    void register_signing_pubkey(const std::string& pid, const std::string& pq_pubkey_bytes);

    // register in-memory pointer (for demo)
    void register_participant_ptr(Participant* p, const std::string& pid);

    // Participant submits:
    //  - ct : ciphertext object (kept for aggregation)
    //  - serialized_ct : the serialized ciphertext string (used for signing/verification)
    //  - sig_bytes : PQ signature over serialized_ct
    //  - zk_proof : placeholder string for ZK proof
    bool register_submission(const std::string& pid,
                             const Ciphertext<DCRTPoly>& ct,
                             const std::string& serialized_ct,
                             const std::string& sig_bytes,
                             const std::string& zk_proof = "");

    // After server computes aggregated ciphertext, main will broadcast serialized_agg to participants.
    // Participants produce a signature over serialized_agg (simulates partial-decryption signing).
    // Server will verify those signatures via this call.
    bool register_partial_signature(const std::string& pid,
                                    const std::string& serialized_agg,
                                    const std::string& sig_bytes,
                                    const std::string& zk_proof = "");

    // Build BST and return aggregated ciphertext (also prints tree details)
    Ciphertext<DCRTPoly> getAggregatedCiphertext();

    // Decrypt the aggregate using server secret key and print average (scale_factor used by clients)
    bool decryptAggregateAndPrint(const Ciphertext<DCRTPoly>& aggregate_ct, size_t n_participants, double scale_factor);

private:
    // Helper to be robust to OpenFHE API differences for Decrypt return type
    template <typename T>
    static bool decrypt_result_ok(const T &r) {
        if constexpr (std::is_same_v<T, bool>) {
            return r;
        } else {
            // common DecryptResult-like types have .isValid
            try {
                return r.isValid;
            } catch (...) {
                return false;
            }
        }
    }

private:
    size_t expected_count;
    CryptoContext<DCRTPoly> cc;
    KeyPair<DCRTPoly> serverKeyPair;

    // state
    std::unordered_map<std::string, Ciphertext<DCRTPoly>> submissions;
    std::unordered_map<std::string, std::vector<uint8_t>> signingPublicKeys;
    std::unordered_map<std::string, Participant*> participantPtrs;

    // partial signature receipts (just store sigs for logging)
    std::unordered_map<std::string, std::string> partialSigs;

    // synchronization
    mutable std::mutex mtx;
};
