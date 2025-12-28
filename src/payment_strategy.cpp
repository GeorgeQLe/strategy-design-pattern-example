/**
 * @file payment_strategy.cpp
 * @brief Implementation of Payment Processing Strategies
 *
 * This file contains the implementation details of each payment strategy.
 * In a production system, these would connect to real payment gateways.
 */

#include "payment_strategy.hpp"
#include <random>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <algorithm>

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================

/**
 * @brief Generate a random transaction ID
 *
 * Creates a unique identifier for the transaction. In production,
 * this would come from the payment gateway or be a UUID.
 *
 * Format: TXN-XXXXXXXX where X is alphanumeric
 */
static std::string generate_transaction_id() {
    static const char alphanum[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, sizeof(alphanum) - 2);

    std::string id = "TXN-";
    for (int i = 0; i < 8; ++i) {
        id += alphanum[dis(gen)];
    }
    return id;
}

// ============================================================================
// CREDIT CARD PAYMENT IMPLEMENTATION
// ============================================================================

CreditCardPayment::CreditCardPayment(std::string card_number, std::string expiry,
                                     std::string cvv, std::string name)
    : card_number_(std::move(card_number))
    , expiry_date_(std::move(expiry))
    , cvv_(std::move(cvv))
    , cardholder_name_(std::move(name))
{
    // Constructor uses member initializer list for efficiency
    // std::move avoids unnecessary string copies
}

bool CreditCardPayment::validate_card_number(const std::string& number) const {
    /**
     * LUHN ALGORITHM EXPLAINED:
     * -------------------------
     * 1. Starting from the rightmost digit, double every second digit
     * 2. If doubling results in a number > 9, subtract 9
     * 3. Sum all digits
     * 4. If the sum is divisible by 10, the number is valid
     *
     * Example for 4532015112830366:
     * Original:  4 5 3 2 0 1 5 1 1 2 8 3 0 3 6 6
     * Doubled:   8 5 6 2 0 1 10 1 2 2 16 3 0 3 12 6
     * Adjusted:  8 5 6 2 0 1 1 1 2 2 7 3 0 3 3 6
     * Sum: 50, which is divisible by 10, so valid!
     */

    // Remove any spaces or dashes from the card number
    std::string digits;
    for (char c : number) {
        if (std::isdigit(c)) {
            digits += c;
        }
    }

    // Card numbers are typically 13-19 digits
    if (digits.length() < 13 || digits.length() > 19) {
        return false;
    }

    int sum = 0;
    bool double_digit = false;

    // Process from right to left
    for (int i = static_cast<int>(digits.length()) - 1; i >= 0; --i) {
        int digit = digits[i] - '0';

        if (double_digit) {
            digit *= 2;
            if (digit > 9) {
                digit -= 9;  // Same as adding the two digits together
            }
        }

        sum += digit;
        double_digit = !double_digit;
    }

    return (sum % 10) == 0;
}

bool CreditCardPayment::validate_expiry() const {
    /**
     * Parse the expiry date and check if it's in the future.
     * Expected format: MM/YY
     *
     * Note: In production, you'd also consider timezone and
     * typically give until the end of the expiry month.
     */
    if (expiry_date_.length() != 5 || expiry_date_[2] != '/') {
        return false;
    }

    try {
        int month = std::stoi(expiry_date_.substr(0, 2));
        int year = std::stoi(expiry_date_.substr(3, 2)) + 2000;  // Convert YY to YYYY

        if (month < 1 || month > 12) {
            return false;
        }

        // Get current date
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        auto* local = std::localtime(&time);

        int current_year = local->tm_year + 1900;
        int current_month = local->tm_mon + 1;

        // Card is valid if expiry is in the future
        if (year > current_year) return true;
        if (year == current_year && month >= current_month) return true;

        return false;
    } catch (...) {
        return false;
    }
}

PaymentResult CreditCardPayment::process_payment(double amount) {
    /**
     * CREDIT CARD PROCESSING FLOW:
     * ----------------------------
     * 1. Validate card number (Luhn check)
     * 2. Verify card hasn't expired
     * 3. Authorization request to issuing bank
     * 4. If approved, capture the funds
     * 5. Return transaction ID
     *
     * This is a simulation - real processing would involve:
     * - PCI DSS compliant handling
     * - Tokenization of card data
     * - Communication with payment gateway
     * - 3D Secure authentication for online payments
     */

    std::cout << std::format("[CreditCard] Processing ${:.2f} payment...\n", amount);

    // Step 1: Validate card number
    if (!validate_card_number(card_number_)) {
        return {false, "", "Invalid card number - failed Luhn check"};
    }
    std::cout << "[CreditCard] Card number validated (Luhn check passed)\n";

    // Step 2: Check expiry
    if (!validate_expiry()) {
        return {false, "", "Card has expired"};
    }
    std::cout << "[CreditCard] Expiry date validated\n";

    // Step 3: CVV validation (simplified)
    if (cvv_.length() < 3 || cvv_.length() > 4) {
        return {false, "", "Invalid CVV"};
    }

    // Step 4 & 5: Simulate authorization and capture
    std::cout << std::format("[CreditCard] Authorizing charge for {} {}...\n",
                             cardholder_name_, card_number_.substr(card_number_.length() - 4));

    // Simulate network delay and processing
    std::string txn_id = generate_transaction_id();

    std::cout << std::format("[CreditCard] Payment approved! Transaction: {}\n", txn_id);

    return {true, txn_id, std::format("Payment of ${:.2f} processed successfully", amount)};
}

std::string CreditCardPayment::get_name() const {
    // Mask all but last 4 digits for security
    std::string masked = "Credit Card ending in ";
    if (card_number_.length() >= 4) {
        masked += card_number_.substr(card_number_.length() - 4);
    }
    return masked;
}

// ============================================================================
// PAYPAL PAYMENT IMPLEMENTATION
// ============================================================================

PayPalPayment::PayPalPayment(std::string email)
    : email_(std::move(email))
    , auth_token_("")  // Token obtained during authentication
{
}

bool PayPalPayment::authenticate() {
    /**
     * OAUTH 2.0 FLOW (SIMPLIFIED):
     * ----------------------------
     * 1. Redirect user to PayPal authorization URL
     * 2. User logs in and grants permission
     * 3. PayPal redirects back with authorization code
     * 4. Exchange code for access token
     * 5. Use access token for API calls
     *
     * In production:
     * - Never store passwords - only use tokens
     * - Tokens have expiry times and need refresh
     * - Use PKCE for additional security
     */

    std::cout << std::format("[PayPal] Initiating OAuth flow for {}...\n", email_);
    std::cout << "[PayPal] Redirecting to PayPal login page...\n";
    std::cout << "[PayPal] User authenticated and authorized payment\n";

    // Simulate receiving an access token
    auth_token_ = "pp_access_token_" + std::to_string(
        std::chrono::system_clock::now().time_since_epoch().count());

    std::cout << "[PayPal] OAuth token obtained successfully\n";
    return true;
}

PaymentResult PayPalPayment::process_payment(double amount) {
    /**
     * PAYPAL PAYMENT FLOW:
     * --------------------
     * 1. Authenticate with PayPal (OAuth)
     * 2. Create a payment object on PayPal servers
     * 3. Get approval from user
     * 4. Execute the payment
     * 5. Handle webhooks for status updates
     *
     * PayPal transactions can be:
     * - Instant (from PayPal balance)
     * - Pending (from bank transfer)
     * - On hold (security review)
     */

    std::cout << std::format("[PayPal] Processing ${:.2f} payment...\n", amount);

    // Step 1: Authenticate
    if (!authenticate()) {
        return {false, "", "PayPal authentication failed"};
    }

    // Step 2: Create payment
    std::cout << "[PayPal] Creating payment object...\n";

    // Step 3 & 4: Approval and execution (simulated)
    std::cout << std::format("[PayPal] Payment approved by account: {}\n", email_);

    std::string txn_id = "PAYPAL-" + generate_transaction_id();
    std::cout << std::format("[PayPal] Payment executed! Transaction: {}\n", txn_id);

    return {true, txn_id, std::format("PayPal payment of ${:.2f} completed", amount)};
}

std::string PayPalPayment::get_name() const {
    return std::format("PayPal ({})", email_);
}

// ============================================================================
// CRYPTOCURRENCY PAYMENT IMPLEMENTATION
// ============================================================================

CryptoPayment::CryptoPayment(std::string wallet_address, std::string currency)
    : wallet_address_(std::move(wallet_address))
    , currency_(std::move(currency))
{
}

bool CryptoPayment::validate_wallet_address() const {
    /**
     * WALLET ADDRESS VALIDATION:
     * --------------------------
     * Each cryptocurrency has its own address format:
     *
     * Bitcoin (BTC):
     * - Legacy: starts with 1, 26-35 chars (P2PKH)
     * - SegWit: starts with 3, 26-35 chars (P2SH)
     * - Native SegWit: starts with bc1, 42-62 chars (Bech32)
     *
     * Ethereum (ETH):
     * - Always starts with 0x
     * - Followed by 40 hexadecimal characters
     *
     * This is simplified validation - production code would
     * verify checksums specific to each format.
     */

    if (wallet_address_.empty()) {
        return false;
    }

    if (currency_ == "BTC") {
        // Bitcoin address validation
        if (wallet_address_[0] == '1' || wallet_address_[0] == '3') {
            return wallet_address_.length() >= 26 && wallet_address_.length() <= 35;
        }
        if (wallet_address_.substr(0, 3) == "bc1") {
            return wallet_address_.length() >= 42 && wallet_address_.length() <= 62;
        }
        return false;
    }

    if (currency_ == "ETH") {
        // Ethereum address validation
        if (wallet_address_.substr(0, 2) != "0x") {
            return false;
        }
        if (wallet_address_.length() != 42) {
            return false;
        }
        // Check remaining characters are hex
        for (size_t i = 2; i < wallet_address_.length(); ++i) {
            if (!std::isxdigit(wallet_address_[i])) {
                return false;
            }
        }
        return true;
    }

    // For other currencies, do basic length check
    return wallet_address_.length() >= 20;
}

std::string CryptoPayment::verify_blockchain_transaction(double amount) const {
    /**
     * BLOCKCHAIN VERIFICATION:
     * ------------------------
     * Unlike traditional payments where funds are "pulled" by the merchant,
     * crypto payments are "pushed" by the customer. This means:
     *
     * 1. Generate a unique receiving address for the order
     * 2. Display address and amount to customer
     * 3. Customer sends crypto from their wallet
     * 4. Monitor blockchain for incoming transaction
     * 5. Wait for confirmations (varies by crypto):
     *    - Bitcoin: 6 confirmations (~60 minutes)
     *    - Ethereum: 12 confirmations (~3 minutes)
     *    - For small amounts, fewer confirmations may be acceptable
     *
     * Confirmations provide security against double-spending attacks.
     */

    std::cout << std::format("[Crypto] Waiting for {} transaction of {:.8f} {}...\n",
                             currency_, amount, currency_);
    std::cout << "[Crypto] Monitoring blockchain for incoming transaction...\n";
    std::cout << "[Crypto] Transaction detected in mempool\n";
    std::cout << "[Crypto] Waiting for confirmations...\n";
    std::cout << "[Crypto] Transaction confirmed!\n";

    // Generate a simulated transaction hash
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);

    std::stringstream hash;
    hash << "0x";
    for (int i = 0; i < 64; ++i) {
        hash << std::hex << dis(gen);
    }

    return hash.str();
}

PaymentResult CryptoPayment::process_payment(double amount) {
    /**
     * CRYPTO PAYMENT FLOW:
     * --------------------
     * 1. Validate wallet address format
     * 2. Convert fiat amount to crypto (using exchange rate)
     * 3. Generate unique receiving address
     * 4. Monitor blockchain for payment
     * 5. Verify correct amount received
     * 6. Wait for sufficient confirmations
     *
     * Key differences from traditional payments:
     * - Irreversible: No chargebacks
     * - Public: All transactions visible on blockchain
     * - Variable fees: Network congestion affects costs
     * - Volatility: Exchange rate can change during payment
     */

    std::cout << std::format("[Crypto] Processing ${:.2f} in {} payment...\n", amount, currency_);

    // Step 1: Validate address
    if (!validate_wallet_address()) {
        return {false, "", std::format("Invalid {} wallet address", currency_)};
    }
    std::cout << std::format("[Crypto] Wallet address validated: {}...{}\n",
                             wallet_address_.substr(0, 6),
                             wallet_address_.substr(wallet_address_.length() - 4));

    // Step 2: Calculate crypto amount (simulated exchange rate)
    double crypto_amount = amount / 45000.0;  // Simulated BTC/USD rate
    std::cout << std::format("[Crypto] Amount in {}: {:.8f}\n", currency_, crypto_amount);

    // Step 3-6: Verify transaction on blockchain
    std::string tx_hash = verify_blockchain_transaction(crypto_amount);

    std::cout << std::format("[Crypto] Payment confirmed! TX: {}\n", tx_hash.substr(0, 18) + "...");

    return {true, tx_hash,
            std::format("{} payment of {:.8f} confirmed", currency_, crypto_amount)};
}

std::string CryptoPayment::get_name() const {
    return std::format("{} Wallet ({}...{})",
                       currency_,
                       wallet_address_.substr(0, 6),
                       wallet_address_.substr(wallet_address_.length() - 4));
}

// ============================================================================
// PAYMENT PROCESSOR (CONTEXT) IMPLEMENTATION
// ============================================================================

PaymentProcessor::PaymentProcessor(std::unique_ptr<IPaymentStrategy> strategy)
    : strategy_(std::move(strategy))
{
    /**
     * The constructor takes ownership of the strategy via std::unique_ptr.
     * Using std::move transfers ownership without copying.
     *
     * OWNERSHIP SEMANTICS:
     * After this call, the processor exclusively owns the strategy.
     * When the processor is destroyed, so is the strategy.
     */
}

void PaymentProcessor::set_strategy(std::unique_ptr<IPaymentStrategy> strategy) {
    /**
     * RUNTIME STRATEGY SWITCHING:
     * ---------------------------
     * This is one of the key benefits of the Strategy pattern.
     *
     * Use cases for switching strategies:
     * 1. User selects a different payment method
     * 2. Primary payment fails, falling back to alternative
     * 3. A/B testing different payment flows
     * 4. Regional differences (e.g., different payment popular in different countries)
     *
     * The old strategy is automatically destroyed when we assign a new one.
     */
    strategy_ = std::move(strategy);
}

PaymentResult PaymentProcessor::checkout(double amount) {
    /**
     * DELEGATION:
     * -----------
     * This method delegates the actual payment processing to the current strategy.
     * The processor doesn't know or care how the payment is processed - it just
     * calls the strategy's process_payment method.
     *
     * This is the essence of the Strategy pattern: the algorithm varies
     * independently from the client (PaymentProcessor) that uses it.
     */
    if (!strategy_) {
        return {false, "", "No payment strategy configured"};
    }

    std::cout << "================================\n";
    std::cout << std::format("Starting checkout: ${:.2f}\n", amount);
    std::cout << std::format("Payment method: {}\n", strategy_->get_name());
    std::cout << "================================\n";

    return strategy_->process_payment(amount);
}

std::string PaymentProcessor::current_method() const {
    return strategy_ ? strategy_->get_name() : "None";
}
