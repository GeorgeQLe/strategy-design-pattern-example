/**
 * @file formatting_strategy.hpp
 * @brief Text Formatting Strategy Pattern Implementation
 *
 * This file demonstrates the Strategy Design Pattern applied to
 * text formatting and content generation - a common requirement
 * in content management systems, report generators, and documentation tools.
 *
 * STRATEGY PATTERN IN TEXT FORMATTING:
 * ------------------------------------
 * The same content often needs to be output in different formats:
 * - Plain text for terminals and simple displays
 * - Markdown for documentation and READMEs
 * - HTML for web pages and emails
 * - PDF for printable documents
 * - JSON for APIs
 *
 * The Strategy pattern allows us to:
 * - Define a common content structure
 * - Format output differently without changing content
 * - Add new formats without modifying existing code
 * - Choose format at runtime based on user preference
 *
 * USE CASE: Content Export / Report Generation
 * ---------------------------------------------
 * Common scenarios:
 * - Export user data in different formats (CSV, JSON, XML)
 * - Generate reports for different audiences
 * - Create documentation in multiple formats
 * - Convert between markup languages
 */

#ifndef FORMATTING_STRATEGY_HPP
#define FORMATTING_STRATEGY_HPP

#include <string>
#include <string_view>
#include <memory>
#include <vector>
#include <iostream>
#include <sstream>
#include "compat.hpp"  // C++20 std::format compatibility

/**
 * @brief Represents a document element for formatting
 *
 * A simple structure representing content elements that can be formatted.
 * In a real system, this might be:
 * - DOM nodes for HTML
 * - AST nodes for code
 * - Document elements for office documents
 *
 * This demonstrates the separation of content structure from presentation.
 */
struct ContentElement {
    /**
     * @brief Types of content elements
     *
     * Each element type is formatted differently by each strategy:
     * - HEADING: Title/section header
     * - PARAGRAPH: Block of regular text
     * - LIST_ITEM: Item in a bulleted/numbered list
     * - CODE: Code snippet with monospace formatting
     * - LINK: Hyperlink with URL and display text
     * - EMPHASIS: Emphasized/italic text
     * - STRONG: Bold/strong text
     */
    enum class Type {
        HEADING,      // Section heading (level 1-6)
        PARAGRAPH,    // Regular text paragraph
        LIST_ITEM,    // Bullet point or numbered item
        CODE,         // Code snippet
        LINK,         // Hyperlink (url + text)
        EMPHASIS,     // Italic/emphasized text
        STRONG        // Bold/strong text
    };

    Type type;
    std::string content;      // Main content text
    std::string extra;        // Extra data (e.g., URL for links, language for code)
    int level = 1;            // Level for headings (1-6)
};

/**
 * @brief Represents a complete document to be formatted
 *
 * A Document is a collection of ContentElements that together
 * form a complete piece of content to be rendered.
 *
 * The document structure is independent of the output format -
 * the same document can be rendered as HTML, Markdown, or plain text.
 */
struct Document {
    std::string title;
    std::string author;
    std::vector<ContentElement> elements;

    /**
     * @brief Add a heading to the document
     * @param text Heading text
     * @param level Heading level (1 = largest, 6 = smallest)
     */
    void add_heading(std::string_view text, int level = 1);

    /**
     * @brief Add a paragraph to the document
     * @param text Paragraph content
     */
    void add_paragraph(std::string_view text);

    /**
     * @brief Add a list item to the document
     * @param text Item content
     */
    void add_list_item(std::string_view text);

    /**
     * @brief Add a code block to the document
     * @param code The code content
     * @param language Programming language for syntax highlighting
     */
    void add_code(std::string_view code, std::string_view language = "");

    /**
     * @brief Add a hyperlink to the document
     * @param text Display text
     * @param url Link URL
     */
    void add_link(std::string_view text, std::string_view url);
};

/**
 * @brief C++20 Concept for formatting strategies
 *
 * Defines the compile-time requirements for any formatting strategy:
 * - Must be able to format a complete Document
 * - Must be able to format individual ContentElements
 * - Must provide a name for identification
 */
template<typename T>
concept FormattingStrategy = requires(T formatter,
                                        const Document& doc,
                                        const ContentElement& element) {
    { formatter.format(doc) } -> std::convertible_to<std::string>;
    { formatter.format_element(element) } -> std::convertible_to<std::string>;
    { formatter.get_name() } -> std::convertible_to<std::string>;
};

/**
 * @brief Abstract base class for formatting strategies
 *
 * The Strategy interface for text formatters.
 * Each concrete strategy implements formatting for a specific output format.
 *
 * TEMPLATE METHOD PATTERN COMBINATION:
 * The format() method uses a template method pattern internally:
 * 1. Format document header (title, metadata)
 * 2. Format each content element
 * 3. Format document footer
 *
 * Subclasses override specific formatting methods while
 * inheriting the overall document structure.
 */
class IFormattingStrategy {
public:
    virtual ~IFormattingStrategy() = default;

    /**
     * @brief Format a complete document
     * @param doc The document to format
     * @return Formatted string in the target format
     */
    virtual std::string format(const Document& doc) = 0;

    /**
     * @brief Format a single content element
     * @param element The element to format
     * @return Formatted string for this element
     */
    virtual std::string format_element(const ContentElement& element) = 0;

    /**
     * @brief Get the format name
     * @return Human-readable name of the format
     */
    virtual std::string get_name() const = 0;

    /**
     * @brief Get the file extension for this format
     * @return File extension (e.g., ".md", ".html", ".txt")
     */
    virtual std::string get_extension() const = 0;

protected:
    /**
     * @brief Escape special characters for the format
     * @param text Text to escape
     * @return Escaped text safe for the target format
     *
     * Different formats have different special characters:
     * - HTML: <, >, &, ", '
     * - Markdown: *, _, [, ], etc.
     * - Plain text: None (or terminal escape codes)
     */
    virtual std::string escape(std::string_view text) const = 0;
};

/**
 * @brief Plain Text Formatting Strategy
 *
 * Formats content as simple plain text for:
 * - Terminal/console output
 * - Simple text files
 * - Environments without markup support
 * - Accessibility (screen readers)
 *
 * FORMATTING RULES:
 * - Headings: UPPERCASE with underlines
 * - Lists: Simple dashes
 * - Code: Indented with pipes
 * - Links: Text followed by URL in parentheses
 * - No colors or special formatting
 */
class PlainTextFormatter : public IFormattingStrategy {
public:
    std::string format(const Document& doc) override;
    std::string format_element(const ContentElement& element) override;
    std::string get_name() const override;
    std::string get_extension() const override;

protected:
    std::string escape(std::string_view text) const override;

private:
    /**
     * @brief Create underline for headings
     * @param length Length of the underline
     * @param level Heading level (affects character used)
     * @return Underline string
     */
    std::string make_underline(size_t length, int level) const;
};

/**
 * @brief Markdown Formatting Strategy
 *
 * Formats content as Markdown for:
 * - GitHub READMEs and documentation
 * - Static site generators (Jekyll, Hugo)
 * - Note-taking apps (Obsidian, Notion)
 * - Technical documentation
 *
 * MARKDOWN SYNTAX:
 * - Headings: # (number of # indicates level)
 * - Lists: - or * for bullets, 1. for numbered
 * - Code: ``` for blocks, ` for inline
 * - Links: [text](url)
 * - Emphasis: *italic* or _italic_
 * - Strong: **bold** or __bold__
 *
 * This formatter uses GitHub-Flavored Markdown (GFM) syntax.
 */
class MarkdownFormatter : public IFormattingStrategy {
public:
    std::string format(const Document& doc) override;
    std::string format_element(const ContentElement& element) override;
    std::string get_name() const override;
    std::string get_extension() const override;

protected:
    std::string escape(std::string_view text) const override;
};

/**
 * @brief HTML Formatting Strategy
 *
 * Formats content as HTML for:
 * - Web pages
 * - Email newsletters
 * - Rich text displays
 * - Web-based documentation
 *
 * HTML ELEMENTS USED:
 * - Headings: <h1> through <h6>
 * - Paragraphs: <p>
 * - Lists: <ul> and <li>
 * - Code: <pre><code> for blocks
 * - Links: <a href="...">
 * - Emphasis: <em>
 * - Strong: <strong>
 *
 * SECURITY NOTE:
 * HTML requires careful escaping of special characters
 * to prevent XSS (Cross-Site Scripting) attacks.
 * Always escape user-provided content!
 */
class HTMLFormatter : public IFormattingStrategy {
private:
    bool include_wrapper_;  // Include <html>, <head>, <body> tags
    std::string css_class_; // Optional CSS class for styling

public:
    /**
     * @brief Construct HTML formatter
     * @param include_wrapper If true, include full HTML document structure
     * @param css_class Optional CSS class to add to container
     */
    explicit HTMLFormatter(bool include_wrapper = true, std::string css_class = "");

    std::string format(const Document& doc) override;
    std::string format_element(const ContentElement& element) override;
    std::string get_name() const override;
    std::string get_extension() const override;

protected:
    /**
     * @brief HTML-escape special characters
     *
     * Converts:
     * - < to &lt;
     * - > to &gt;
     * - & to &amp;
     * - " to &quot;
     * - ' to &#39;
     *
     * This prevents XSS attacks and ensures correct rendering.
     */
    std::string escape(std::string_view text) const override;
};

/**
 * @brief The Context class that uses formatting strategies
 *
 * DocumentFormatter is the "Context" in the Strategy pattern.
 * It provides a clean interface for formatting documents while
 * allowing runtime format selection.
 *
 * RESPONSIBILITIES:
 * - Maintain the current formatting strategy
 * - Provide convenience methods for common operations
 * - Allow runtime strategy switching
 * - Optionally write output to files
 *
 * This demonstrates how the Strategy pattern decouples
 * the "what" (document content) from the "how" (output format).
 */
class DocumentFormatter {
private:
    std::unique_ptr<IFormattingStrategy> strategy_;

public:
    /**
     * @brief Construct with a formatting strategy
     * @param strategy The output format to use
     */
    explicit DocumentFormatter(std::unique_ptr<IFormattingStrategy> strategy);

    /**
     * @brief Change the formatting strategy
     * @param strategy New format to use
     *
     * Allows switching output format at runtime.
     * Use cases:
     * - User selects export format
     * - Generate same content in multiple formats
     * - A/B testing different presentations
     */
    void set_strategy(std::unique_ptr<IFormattingStrategy> strategy);

    /**
     * @brief Format a document using current strategy
     * @param doc Document to format
     * @return Formatted string
     */
    std::string format(const Document& doc);

    /**
     * @brief Format document and print to console
     * @param doc Document to display
     */
    void display(const Document& doc);

    /**
     * @brief Get file extension for current format
     * @return Extension including dot (e.g., ".html")
     */
    std::string get_extension() const;

    /**
     * @brief Get name of current format
     */
    std::string current_format() const;
};

#endif // FORMATTING_STRATEGY_HPP
