// // participant.h
// #pragma once
// #include "openfhe.h"
// #include <string>
// #include <vector>
// #include <oqs/oqs.h>
// #include "server.h"
// #include <mutex>
// using namespace lbcrypto;

// class Server;

// class Participant {
// public:
//     Participant(const std::string& id, double value, CryptoContext<DCRTPoly>& context);

//     // Local keygen exposed (returns local KeyPair)
//     KeyPair<DCRTPoly> localKeyGen();

//     // After joint pubkey/usage or server pubkey is known, set it if needed
//     void setServerPublicKey(const PublicKey<DCRTPoly>& serverPub);

//     // Encrypt and submit (serializes local public key & sends to server)
//     bool encrypt_and_submit(Server& server);

//     std::string id() const { return pid; }

//     Ciphertext<DCRTPoly> computePartialDecryption(const Ciphertext<DCRTPoly>& cSum);


// private:
//     std::string pid;
//     double value;
//     CryptoContext<DCRTPoly> cc;
//     KeyPair<DCRTPoly> kp;
//     PublicKey<DCRTPoly> serverPub;

//     // --- Post-Quantum (ML-DSA) keys ---
//     OQS_SIG* pq_sig = nullptr;
//     std::mutex mtx;  
//     std::vector<uint8_t> pq_public_key;
//     std::vector<uint8_t> pq_secret_key;
// // unused in stage1 unless you want to encrypt under server's key
// };



// BST VERSION STARTING
// #pragma once
// #include "openfhe.h"
// #include <string>
// #include <vector>
// #include <oqs/oqs.h>
// #include <mutex>

// using namespace lbcrypto;

// class Server;

// class Participant {
// public:
//     Participant(const std::string& id, double value, CryptoContext<DCRTPoly>& context);

//     // Set server public key (everyone encrypts under same server pubkey)
//     void setServerPublicKey(const PublicKey<DCRTPoly>& serverPub);

//     // Encrypt salary, sign the ciphertext, register pq pubkey and submit to server
//     bool encrypt_and_submit(Server& server);

//     std::string id() const { return pid; }

// private:
//     std::string pid;
//     double value;
//     CryptoContext<DCRTPoly> cc;
//     KeyPair<DCRTPoly> kp; // local keypair (not used for final decryption in this patch)
//     PublicKey<DCRTPoly> serverPub;

//     // PQ signing keys
//     OQS_SIG* pq_sig = nullptr;
//     std::vector<uint8_t> pq_public_key;
//     std::vector<uint8_t> pq_secret_key;
//     std::mutex mtx;
// };


#pragma once
#include "openfhe.h"
#include <string>
#include <vector>
#include <oqs/oqs.h>
#include <mutex>

using namespace lbcrypto;

class Server;

class Participant {
public:
    Participant(const std::string& id, double value, CryptoContext<DCRTPoly>& context);

    // set server pubkey (so participant encrypts under common key)
    void setServerPublicKey(const PublicKey<DCRTPoly>& serverPub);

    // encrypt and submit (returns true on successful submission)
    bool encrypt_and_submit(Server& server);

    // sign the serialized aggregate (simulate partial-decrypt signature)
    std::string sign_serialized_aggregate(const std::string& serialized_agg);

    std::string id() const { return pid; }

private:
    std::string pid;
    double value;
    CryptoContext<DCRTPoly> cc;
    KeyPair<DCRTPoly> kp;
    PublicKey<DCRTPoly> serverPub;

    // PQ signature context + keys
    OQS_SIG* pq_sig = nullptr;
    std::vector<uint8_t> pq_public_key;
    std::vector<uint8_t> pq_secret_key;
    std::mutex mtx;
};
