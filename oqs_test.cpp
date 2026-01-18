#include <oqs/oqs.h>
#include <iostream>
int main() {
    // OQS_init() now returns void in recent versions of liboqs.
    OQS_init();
    std::cout << "✅ liboqs initialized successfully!" << std::endl;
    const char *alg_name = "ML-DSA-65"; // You can change to ML-DSA-44 or ML-DSA-87 if built
    if (OQS_SIG_alg_is_enabled(alg_name)) {
        OQS_SIG *sig = OQS_SIG_new(alg_name);
        if (!sig) {
            std::cerr << "Failed to create OQS_SIG instance for " << alg_name << std::endl;
            return 1;
        }
        std::cout << "Algorithm: " << alg_name << std::endl;
        std::cout << "Public key bytes: " << sig->length_public_key << std::endl;
        std::cout << "Secret key bytes: " << sig->length_secret_key << std::endl;
        std::cout << "Signature bytes: " << sig->length_signature << std::endl;
        OQS_SIG_free(sig);
    } else {
        std::cerr << "Algorithm " << alg_name << " is not enabled in this liboqs build." << std::endl;
    }
    OQS_destroy();
    return 0;
}
