/**
 * @file payment_strategy.hpp
 * @brief Payment Processing Strategy Pattern Implementation
 *
 * This file demonstrates the Strategy Design Pattern from the Gang of Four book
 * applied to a real-world payment processing scenario.
 *
 * STRATEGY PATTERN OVERVIEW:
 * --------------------------
 * Intent: Define a family of algorithms, encapsulate each one, and make them
 *         interchangeable. Strategy lets the algorithm vary independently from
 *         clients that use it.
 *
 * Key Participants:
 * 1. Strategy (IPaymentStrategy) - Declares interface common to all algorithms
 * 2. ConcreteStrategy (CreditCardPayment, PayPalPayment, CryptoPayment) -
 *    Implements the algorithm using the Strategy interface
 * 3. Context (PaymentProcessor) - Maintains a reference to a Strategy object
 *    and delegates to it
 *
 * USE CASE: E-Commerce Payment Processing
 * ----------------------------------------
 * In an e-commerce system, customers can pay using different methods:
 * - Credit/Debit cards
 * - PayPal
 * - Cryptocurrency
 *
 * Each method has different validation rules, processing steps, and APIs.
 * The Strategy pattern allows us to:
 * - Add new payment methods without modifying existing code (Open/Closed Principle)
 * - Switch payment methods at runtime based on user selection
 * - Test each payment strategy in isolation
 */

#ifndef PAYMENT_STRATEGY_HPP
#define PAYMENT_STRATEGY_HPP

#include <string>
#include <memory>
#include <iostream>
#include <stdexcept>
#include <regex>
#include "compat.hpp"  // C++20 std::format compatibility

/**
 * @brief Result of a payment operation
 *
 * Encapsulates the outcome of processing a payment, including:
 * - Success/failure status
 * - Transaction ID for successful payments
 * - Error message for failed payments
 */
struct PaymentResult {
    bool success;
    std::string transaction_id;
    std::string message;
};

/**
 * @brief C++20 Concept defining requirements for a payment strategy
 *
 * This concept ensures at compile-time that any type used as a payment
 * strategy provides the required interface. This is a modern C++20
 * alternative to runtime polymorphism via virtual functions.
 *
 * A valid PaymentStrategy must:
 * 1. Have a process_payment method that takes an amount and returns PaymentResult
 * 2. Have a get_name method that returns a string identifying the strategy
 *
 * Benefits of using concepts:
 * - Compile-time checking (errors caught earlier)
 * - Better error messages compared to SFINAE
 * - Self-documenting code
 */
template<typename T>
concept PaymentStrategy = requires(T strategy, double amount) {
    { strategy.process_payment(amount) } -> std::same_as<PaymentResult>;
    { strategy.get_name() } -> std::convertible_to<std::string>;
};

/**
 * @brief Abstract base class for payment strategies (Traditional OOP approach)
 *
 * This is the "Strategy" participant in the pattern. It defines the interface
 * that all concrete payment strategies must implement.
 *
 * WHY USE AN ABSTRACT CLASS?
 * - Enables runtime polymorphism (selecting strategy at runtime)
 * - Allows storing different strategies in the same container
 * - Compatible with dependency injection frameworks
 *
 * The virtual destructor is essential for proper cleanup when deleting
 * through a base class pointer.
 */
class IPaymentStrategy {
public:
    virtual ~IPaymentStrategy() = default;

    /**
     * @brief Process a payment of the given amount
     * @param amount The payment amount in the default currency
     * @return PaymentResult indicating success/failure and details
     *
     * This is the core algorithm that varies between strategies.
     * Each concrete strategy implements this differently.
     */
    virtual PaymentResult process_payment(double amount) = 0;

    /**
     * @brief Get the human-readable name of this payment method
     * @return String identifying the payment method
     */
    virtual std::string get_name() const = 0;
};

/**
 * @brief Credit Card Payment Strategy
 *
 * Implements payment processing for credit/debit cards.
 *
 * In a real system, this would:
 * - Validate card number using Luhn algorithm
 * - Check expiry date
 * - Verify CVV
 * - Connect to payment gateway (Stripe, Square, etc.)
 * - Handle 3D Secure authentication if required
 *
 * This implementation simulates the process with validation and logging.
 */
class CreditCardPayment : public IPaymentStrategy {
private:
    std::string card_number_;      // Card number (would be tokenized in production)
    std::string expiry_date_;      // Format: MM/YY
    std::string cvv_;              // 3-4 digit security code
    std::string cardholder_name_;  // Name as it appears on card

    /**
     * @brief Validate credit card number using Luhn algorithm
     *
     * The Luhn algorithm (also known as the "modulus 10" algorithm)
     * is a simple checksum formula used to validate credit card numbers.
     *
     * @param number The card number to validate
     * @return true if the card number is valid
     */
    bool validate_card_number(const std::string& number) const;

    /**
     * @brief Check if the card has expired
     * @return true if the card is still valid
     */
    bool validate_expiry() const;

public:
    /**
     * @brief Construct a credit card payment strategy
     *
     * @param card_number The credit card number
     * @param expiry MM/YY format expiry date
     * @param cvv Security code
     * @param name Cardholder name
     */
    CreditCardPayment(std::string card_number, std::string expiry,
                      std::string cvv, std::string name);

    PaymentResult process_payment(double amount) override;
    std::string get_name() const override;
};

/**
 * @brief PayPal Payment Strategy
 *
 * Implements payment via PayPal's OAuth-based flow.
 *
 * In a real system, this would:
 * - Redirect user to PayPal login
 * - Handle OAuth token exchange
 * - Create payment on PayPal's servers
 * - Execute payment after user approval
 * - Handle webhooks for payment status updates
 *
 * This implementation simulates the OAuth redirect flow.
 */
class PayPalPayment : public IPaymentStrategy {
private:
    std::string email_;            // PayPal account email
    std::string auth_token_;       // OAuth access token (simulated)

    /**
     * @brief Simulate OAuth authentication with PayPal
     *
     * In production, this would involve:
     * 1. Redirecting to PayPal's authorization endpoint
     * 2. User logs in and approves the payment
     * 3. PayPal redirects back with authorization code
     * 4. Exchange code for access token
     *
     * @return true if authentication successful
     */
    bool authenticate();

public:
    /**
     * @brief Construct a PayPal payment strategy
     * @param email The PayPal account email
     */
    explicit PayPalPayment(std::string email);

    PaymentResult process_payment(double amount) override;
    std::string get_name() const override;
};

/**
 * @brief Cryptocurrency Payment Strategy
 *
 * Implements payment via cryptocurrency (Bitcoin, Ethereum, etc.).
 *
 * In a real system, this would:
 * - Generate a unique wallet address for the transaction
 * - Monitor the blockchain for incoming transactions
 * - Wait for sufficient confirmations
 * - Handle network fees and exchange rate calculations
 *
 * Crypto payments are fundamentally different:
 * - Push model (customer sends) vs Pull model (merchant charges)
 * - Irreversible transactions
 * - Variable confirmation times
 */
class CryptoPayment : public IPaymentStrategy {
private:
    std::string wallet_address_;   // Customer's wallet address
    std::string currency_;         // BTC, ETH, etc.

    /**
     * @brief Validate cryptocurrency wallet address format
     *
     * Different cryptocurrencies have different address formats:
     * - Bitcoin: Starts with 1, 3, or bc1
     * - Ethereum: Starts with 0x, 40 hex characters
     *
     * @return true if the wallet address appears valid
     */
    bool validate_wallet_address() const;

    /**
     * @brief Simulate blockchain transaction verification
     *
     * In production, this would:
     * 1. Query blockchain nodes for transaction
     * 2. Verify transaction amount and recipient
     * 3. Wait for minimum confirmations (e.g., 6 for Bitcoin)
     *
     * @param amount Expected payment amount
     * @return Transaction hash if verified
     */
    std::string verify_blockchain_transaction(double amount) const;

public:
    /**
     * @brief Construct a crypto payment strategy
     * @param wallet_address The customer's cryptocurrency wallet
     * @param currency The cryptocurrency type (BTC, ETH, etc.)
     */
    CryptoPayment(std::string wallet_address, std::string currency = "BTC");

    PaymentResult process_payment(double amount) override;
    std::string get_name() const override;
};

/**
 * @brief The Context class that uses payment strategies
 *
 * This is the "Context" participant in the Strategy pattern. It:
 * - Maintains a reference to the current strategy
 * - Provides an interface for clients to trigger the algorithm
 * - Allows runtime switching of strategies
 *
 * KEY DESIGN DECISIONS:
 * 1. Uses std::unique_ptr for exclusive ownership of the strategy
 * 2. Provides set_strategy() for runtime strategy switching
 * 3. Delegates all payment logic to the current strategy
 *
 * This separation means PaymentProcessor doesn't need to know HOW
 * payments are processed - it just delegates to whatever strategy
 * is currently set.
 */
class PaymentProcessor {
private:
    std::unique_ptr<IPaymentStrategy> strategy_;

public:
    /**
     * @brief Construct a processor with an initial strategy
     * @param strategy The initial payment strategy (takes ownership)
     *
     * Using std::unique_ptr ensures:
     * - Clear ownership semantics (processor owns the strategy)
     * - Automatic cleanup when processor is destroyed
     * - No memory leaks
     */
    explicit PaymentProcessor(std::unique_ptr<IPaymentStrategy> strategy);

    /**
     * @brief Change the payment strategy at runtime
     * @param strategy The new strategy to use
     *
     * This is a key benefit of the Strategy pattern - the ability
     * to change algorithms at runtime. For example:
     * - User selects different payment method
     * - Fallback to alternative payment if one fails
     * - A/B testing different payment flows
     */
    void set_strategy(std::unique_ptr<IPaymentStrategy> strategy);

    /**
     * @brief Process a payment using the current strategy
     * @param amount The payment amount
     * @return PaymentResult from the strategy
     *
     * This method delegates to the current strategy.
     * The processor doesn't know or care how the payment is processed.
     */
    PaymentResult checkout(double amount);

    /**
     * @brief Get the name of the current payment method
     * @return Human-readable name of current strategy
     */
    std::string current_method() const;
};

#endif // PAYMENT_STRATEGY_HPP
