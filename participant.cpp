// // participant.cpp
// #include "participant.h"
// #include "server.h"
// #include "openfhe/pke/schemerns/rns-ser.h"
// #include "utils/serial.h"
// #include <iostream>
// #include <stdexcept>
// #include <vector>
// using namespace lbcrypto;
// Participant::Participant(const std::string& id, double val, CryptoContext<DCRTPoly>& context)
//     : pid(id), value(val), cc(context) {

//     kp = cc->KeyGen();
//     if (!kp.good()) {
//         throw std::runtime_error("Participant key generation failed for " + pid);
//     }

//     std::cout << "[Participant " << pid << "] generated local keypair. value=" << value << "\n";
// }

// KeyPair<DCRTPoly> Participant::localKeyGen() {
//     return kp;
// }

// void Participant::setServerPublicKey(const PublicKey<DCRTPoly>& serverPubKey) {
//     serverPub = serverPubKey;
// }

// bool Participant::encrypt_and_submit(Server& server) {
//     try {
//         // Step 1: Create CKKS plaintext (force vector<double> to avoid overload ambiguity)
//         std::vector<double> valVec = { value };
//         Plaintext ptxt = cc->MakeCKKSPackedPlaintext(valVec);

//         // Encrypt using server or local public key
//         Ciphertext<DCRTPoly> ct;
//         if (serverPub) {
//             ct = cc->Encrypt(serverPub, ptxt);
//         } else {
//             ct = cc->Encrypt(kp.publicKey, ptxt);
//         }

//         // Step 2: Initialize ML-DSA post-quantum signature context
//         pq_sig = OQS_SIG_new("ML-DSA-65");
//         if (!pq_sig) {
//             std::cerr << "[Participant " << pid << "] Failed to initialize ML-DSA.\n";
//             return false;
//         }

//         pq_public_key.resize(pq_sig->length_public_key);
//         pq_secret_key.resize(pq_sig->length_secret_key);

//         if (OQS_SIG_keypair(pq_sig, pq_public_key.data(), pq_secret_key.data()) != OQS_SUCCESS) {
//             std::cerr << "[Participant " << pid << "] ML-DSA keypair generation failed.\n";
//             OQS_SIG_free(pq_sig);
//             return false;
//         }

//         std::cout << "[Participant " << pid << "] ML-DSA keys generated.\n";

//         // Step 3: Register PQ public key with the server BEFORE submission
//         std::string pq_pub_str(reinterpret_cast<char*>(pq_public_key.data()), pq_public_key.size());
//         server.register_signing_pubkey(pid, pq_pub_str);

//         // Step 4: Serialize OpenFHE public key
//         std::string pubkey_bytes;
//         try {
//             pubkey_bytes = Serial::SerializeToString(kp.publicKey);
//             std::cout << "[Participant " << pid << "] Serialized public key ("
//                       << pubkey_bytes.size() << " bytes)\n";
//         } catch (const std::exception& e) {
//             std::cerr << "[Participant " << pid << "] ERROR serializing public key: "
//                       << e.what() << "\n";
//             OQS_SIG_free(pq_sig);
//             return false;
//         }

//         // Step 5: Serialize ciphertext
//         std::string serialized_ct;
//         try {
//             serialized_ct = Serial::SerializeToString(ct);
//         } catch (const std::exception& e) {
//             std::cerr << "[Participant " << pid << "] ERROR serializing ciphertext: "
//                       << e.what() << "\n";
//             OQS_SIG_free(pq_sig);
//             return false;
//         }

//         // Step 6: Create message to sign = pubkey + ciphertext
//         std::string message = pubkey_bytes + serialized_ct;
//         std::vector<uint8_t> signature(pq_sig->length_signature);
//         size_t siglen = 0;

//         if (OQS_SIG_sign(
//                 pq_sig,
//                 signature.data(), &siglen,
//                 reinterpret_cast<const uint8_t*>(message.data()), message.size(),
//                 pq_secret_key.data()) != OQS_SUCCESS) {
//             std::cerr << "[Participant " << pid << "] Signature generation failed.\n";
//             OQS_SIG_free(pq_sig);
//             return false;
//         }

//         std::string sig_bytes(reinterpret_cast<char*>(signature.data()), siglen);
//         std::string zk_proof = ""; // placeholder for future zero-knowledge proof

//         // Step 7: Submit to server
//         bool ok = server.register_submission(pid, ct, pubkey_bytes, sig_bytes, zk_proof);
//         OQS_SIG_free(pq_sig);

//         if (!ok) {
//             std::cerr << "[Participant " << pid << "] Submission failed.\n";
//             return false;
//         }

//         std::cout << "[Participant " << pid << "] Submission completed successfully.\n";
//         return true;

//     } catch (const std::exception& e) {
//         std::cerr << "[Participant " << pid << "] Exception: " << e.what() << "\n";
//         if (pq_sig) OQS_SIG_free(pq_sig);
//         return false;
//     }

// }
// Ciphertext<DCRTPoly> Participant::computePartialDecryption(const Ciphertext<DCRTPoly>& cSum) {
//     std::lock_guard<std::mutex> lock(mtx);
//     auto cc = this->cc;  // fix name (not 'context')

//     if (!cc) {
//         std::cerr << "[" << pid << "] Context not set!" << std::endl;
//         return nullptr;
//     }

//     std::vector<Ciphertext<DCRTPoly>> partial;
//     try {
//         partial = cc->MultipartyDecryptLead({cSum}, this->kp.secretKey);
//         std::cout << "[" << pid << "] Computed partial decryption share.\n";
//     } catch (const std::exception& e) {
//         std::cerr << "[" << pid << "] Error in partial decryption: " << e.what() << std::endl;
//         return nullptr;
//     }

//     return partial[0];
// }



// BST VERSION STARTING
// #include "participant.h"
// #include "server.h"
// #include "openfhe/pke/schemerns/rns-ser.h"
// #include "utils/serial.h"
// #include "openfhe/pke/cryptocontext-ser.h"
// #include "openfhe/pke/schemerns/rns-ser.h"
// #include "openfhe/pke/scheme/ckksrns/ckksrns-ser.h"
// #include "utils/serial.h"
// #include <iostream>
// #include <stdexcept>

// using namespace lbcrypto;

// Participant::Participant(const std::string& id, double val, CryptoContext<DCRTPoly>& context)
//     : pid(id), value(val), cc(context) {

//     kp = cc->KeyGen();
//     if (!kp.good()) {
//         throw std::runtime_error("Participant key generation failed for " + pid);
//     }
//     std::cout << "[Participant " << pid << "] generated local keypair. value=" << value << "\n";
// }

// void Participant::setServerPublicKey(const PublicKey<DCRTPoly>& serverPubKey) {
//     serverPub = serverPubKey;
// }

// bool Participant::encrypt_and_submit(Server& server) {
//     try {
//         // Create plaintext
//         std::vector<double> vec = { value };
//         Plaintext ptxt = cc->MakeCKKSPackedPlaintext(vec);

//         // Encrypt under server public key
//         Ciphertext<DCRTPoly> ct;
//         if (serverPub) {
//             ct = cc->Encrypt(serverPub, ptxt);
//         } else {
//             ct = cc->Encrypt(kp.publicKey, ptxt); // fallback (shouldn't happen)
//         }

//         // Setup PQ signature (ML-DSA-65)
//         pq_sig = OQS_SIG_new("ML-DSA-65");
//         if (!pq_sig) {
//             std::cerr << "[Participant " << pid << "] OQS_SIG_new failed\n";
//             return false;
//         }

//         pq_public_key.resize(pq_sig->length_public_key);
//         pq_secret_key.resize(pq_sig->length_secret_key);
//         if (OQS_SIG_keypair(pq_sig, pq_public_key.data(), pq_secret_key.data()) != OQS_SUCCESS) {
//             std::cerr << "[Participant " << pid << "] PQ keypair generation failed\n";
//             OQS_SIG_free(pq_sig);
//             pq_sig = nullptr;
//             return false;
//         }

//         // Register PQ pubkey with server
//         std::string pq_pub_str(reinterpret_cast<char*>(pq_public_key.data()), pq_public_key.size());
//         server.register_signing_pubkey(pid, pq_pub_str);

//         // Serialize ciphertext and sign
//         std::string serialized_ct = Serial::SerializeToString(ct);
//         std::vector<uint8_t> signature(pq_sig->length_signature);
//         size_t siglen = 0;

//         if (OQS_SIG_sign(pq_sig,
//                          signature.data(), &siglen,
//                          reinterpret_cast<const uint8_t*>(serialized_ct.data()), serialized_ct.size(),
//                          pq_secret_key.data()) != OQS_SUCCESS) {
//             std::cerr << "[Participant " << pid << "] Signature generation failed\n";
//             OQS_SIG_free(pq_sig);
//             pq_sig = nullptr;
//             return false;
//         }

//         std::string sig_bytes(reinterpret_cast<char*>(signature.data()), siglen);
//         std::string zk_proof = ""; // placeholder

//         // Submit to server (pubkey_bytes omitted to avoid huge OpenFHE serialization in path)
//         bool ok = server.register_submission(pid, ct, "", sig_bytes, zk_proof);

//         OQS_SIG_free(pq_sig);
//         pq_sig = nullptr;

//         if (!ok) {
//             std::cerr << "[Participant " << pid << "] Submission failed\n";
//             return false;
//         }

//         std::cout << "[Participant " << pid << "] Submission completed successfully\n";
//         return true;
//     } catch (const std::exception& e) {
//         std::cerr << "[Participant " << pid << "] Exception: " << e.what() << "\n";
//         if (pq_sig) { OQS_SIG_free(pq_sig); pq_sig = nullptr; }
//         return false;
//     }
// }


#include "participant.h"
#include "server.h"

// serialization & cereal registration must appear in a single TU — participant and main will include it
#include "openfhe/pke/schemerns/rns-ser.h"
#include "utils/serial.h"

#include <iostream>
#include <stdexcept>

using namespace lbcrypto;

Participant::Participant(const std::string& id, double val, CryptoContext<DCRTPoly>& context)
    : pid(id), value(val), cc(context) {

    kp = cc->KeyGen();
    if (!kp.good()) {
        throw std::runtime_error("Participant key generation failed for " + pid);
    }

    std::cout << "[Participant " << pid << "] generated local keypair. value=" << value << "\n";
}

void Participant::setServerPublicKey(const PublicKey<DCRTPoly>& serverPubKey) {
    serverPub = serverPubKey;
}

bool Participant::encrypt_and_submit(Server& server) {
    try {
        // Plaintext and encryption (encrypt under server public key for compatibility)
        std::vector<double> valVec = { value };
        Plaintext ptxt = cc->MakeCKKSPackedPlaintext(valVec);
        Ciphertext<DCRTPoly> ct;
        if (serverPub) ct = cc->Encrypt(serverPub, ptxt);
        else ct = cc->Encrypt(kp.publicKey, ptxt);

        // generate ML-DSA keypair
        pq_sig = OQS_SIG_new("ML-DSA-65");
        if (!pq_sig) {
            std::cerr << "[Participant " << pid << "] Failed to initialize ML-DSA.\n";
            return false;
        }

        pq_public_key.resize(pq_sig->length_public_key);
        pq_secret_key.resize(pq_sig->length_secret_key);
        if (OQS_SIG_keypair(pq_sig, pq_public_key.data(), pq_secret_key.data()) != OQS_SUCCESS) {
            std::cerr << "[Participant " << pid << "] ML-DSA keypair generation failed.\n";
            OQS_SIG_free(pq_sig);
            return false;
        }
        std::cout << "[Participant " << pid << "] ML-DSA keys generated.\n";

        // register PQ public key with server
        std::string pq_pub_str(reinterpret_cast<char*>(pq_public_key.data()), pq_public_key.size());
        server.register_signing_pubkey(pid, pq_pub_str);

        // serialize ciphertext (we do this here; server won't include cereal registration headers)
        std::string serialized_ct = Serial::SerializeToString(ct);

        // sign serialized ciphertext
        std::vector<uint8_t> signature(pq_sig->length_signature);
        size_t siglen = 0;
        if (OQS_SIG_sign(pq_sig,
                         signature.data(), &siglen,
                         reinterpret_cast<const uint8_t*>(serialized_ct.data()), serialized_ct.size(),
                         pq_secret_key.data()) != OQS_SUCCESS) {
            std::cerr << "[Participant " << pid << "] Signature generation failed.\n";
            OQS_SIG_free(pq_sig);
            return false;
        }
        std::string sig_bytes(reinterpret_cast<char*>(signature.data()), siglen);

        // submit (ct object, serialized string, signature bytes)
        bool ok = server.register_submission(pid, ct, serialized_ct, sig_bytes, /*zk_proof*/"");
        OQS_SIG_free(pq_sig);
        pq_sig = nullptr;
        if (!ok) {
            std::cerr << "[Participant " << pid << "] Submission failed\n";
            return false;
        }

        std::cout << "[Participant " << pid << "] Submission completed successfully\n";
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[Participant " << pid << "] Exception: " << e.what() << "\n";
        if (pq_sig) OQS_SIG_free(pq_sig);pq_sig = nullptr;
        return false;
    }
}


std::string Participant::sign_serialized_aggregate(const std::string& serialized_agg) {
    std::lock_guard<std::mutex> lg(mtx);

    if (pq_secret_key.empty() || pq_public_key.empty()) {
        std::cerr << "[Participant " << pid << "] No PQ keypair available for signing.\n";
        return "";
    }

    pq_sig = OQS_SIG_new("ML-DSA-65");
    if (!pq_sig) {
        std::cerr << "[Participant " << pid << "] sign_serialized_aggregate: failed to reinit ML-DSA context\n";
        return "";
    }
    std::vector<uint8_t> signature(pq_sig->length_signature);
    size_t siglen = 0;

    if (OQS_SIG_sign(pq_sig,
                     signature.data(), &siglen,
                     reinterpret_cast<const uint8_t*>(serialized_agg.data()), serialized_agg.size(),
                     pq_secret_key.data()) != OQS_SUCCESS) {
        std::cerr << "[Participant " << pid << "] sign_serialized_aggregate: signature failed\n";
        OQS_SIG_free(pq_sig);
        pq_sig = nullptr;
        return "";
    }

    std::string sig_bytes(reinterpret_cast<char*>(signature.data()), siglen);

    OQS_SIG_free(pq_sig);
    pq_sig = nullptr;

    return sig_bytes;
}
