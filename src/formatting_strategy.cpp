/**
 * @file formatting_strategy.cpp
 * @brief Implementation of Text Formatting Strategies
 *
 * Contains the actual formatting logic for each output format.
 * Each strategy transforms the same Document structure into
 * different output representations.
 */

#include "formatting_strategy.hpp"
#include <algorithm>
#include <cctype>

// ============================================================================
// DOCUMENT IMPLEMENTATION
// ============================================================================

void Document::add_heading(std::string_view text, int level) {
    /**
     * Add a heading element to the document.
     * Level should be 1-6, where 1 is the largest heading.
     */
    elements.push_back({
        ContentElement::Type::HEADING,
        std::string(text),
        "",
        std::clamp(level, 1, 6)  // Ensure level is valid
    });
}

void Document::add_paragraph(std::string_view text) {
    /**
     * Add a paragraph of regular text.
     * Multiple paragraphs will be separated by blank lines in output.
     */
    elements.push_back({
        ContentElement::Type::PARAGRAPH,
        std::string(text),
        "",
        0
    });
}

void Document::add_list_item(std::string_view text) {
    /**
     * Add a list item.
     * Consecutive list items form a list in the output.
     */
    elements.push_back({
        ContentElement::Type::LIST_ITEM,
        std::string(text),
        "",
        0
    });
}

void Document::add_code(std::string_view code, std::string_view language) {
    /**
     * Add a code block.
     * The language hint enables syntax highlighting in supported formats.
     */
    elements.push_back({
        ContentElement::Type::CODE,
        std::string(code),
        std::string(language),
        0
    });
}

void Document::add_link(std::string_view text, std::string_view url) {
    /**
     * Add a hyperlink.
     * Text is the visible link text, URL is stored in 'extra'.
     */
    elements.push_back({
        ContentElement::Type::LINK,
        std::string(text),
        std::string(url),
        0
    });
}

// ============================================================================
// PLAIN TEXT FORMATTER IMPLEMENTATION
// ============================================================================

std::string PlainTextFormatter::make_underline(size_t length, int level) const {
    /**
     * Create an underline for headings.
     * Different levels get different characters:
     * - Level 1: ===
     * - Level 2: ---
     * - Level 3+: ...
     */
    char ch;
    switch (level) {
        case 1: ch = '='; break;
        case 2: ch = '-'; break;
        default: ch = '.'; break;
    }
    return std::string(length, ch);
}

std::string PlainTextFormatter::escape(std::string_view text) const {
    /**
     * Plain text doesn't need escaping in most cases.
     * We just return the text as-is.
     *
     * In a terminal context, you might want to escape
     * ANSI control sequences, but for simple files this is fine.
     */
    return std::string(text);
}

std::string PlainTextFormatter::format_element(const ContentElement& element) {
    /**
     * FORMAT RULES FOR PLAIN TEXT:
     * - Headings: UPPERCASE text with underline
     * - Paragraphs: Text with word wrapping
     * - Lists: Dash prefix
     * - Code: Indented with | prefix
     * - Links: Text followed by (URL)
     */

    std::ostringstream oss;

    switch (element.type) {
        case ContentElement::Type::HEADING: {
            // Convert heading to uppercase
            std::string upper = element.content;
            std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
            oss << upper << "\n";
            oss << make_underline(element.content.length(), element.level) << "\n";
            break;
        }

        case ContentElement::Type::PARAGRAPH:
            oss << escape(element.content) << "\n";
            break;

        case ContentElement::Type::LIST_ITEM:
            oss << "  - " << escape(element.content) << "\n";
            break;

        case ContentElement::Type::CODE:
            // Prefix each line with | for visual distinction
            oss << "\n";
            {
                std::istringstream lines(element.content);
                std::string line;
                while (std::getline(lines, line)) {
                    oss << "    | " << line << "\n";
                }
            }
            oss << "\n";
            break;

        case ContentElement::Type::LINK:
            oss << escape(element.content) << " (" << element.extra << ")";
            break;

        case ContentElement::Type::EMPHASIS:
            oss << "_" << escape(element.content) << "_";
            break;

        case ContentElement::Type::STRONG:
            oss << "*" << escape(element.content) << "*";
            break;
    }

    return oss.str();
}

std::string PlainTextFormatter::format(const Document& doc) {
    /**
     * FORMAT COMPLETE DOCUMENT AS PLAIN TEXT:
     * 1. Title in box or prominent header
     * 2. Author information
     * 3. Separator line
     * 4. All content elements
     */

    std::ostringstream oss;

    // Document title as header
    if (!doc.title.empty()) {
        std::string border(doc.title.length() + 4, '=');
        oss << border << "\n";
        oss << "  " << doc.title << "\n";
        oss << border << "\n";
    }

    // Author info
    if (!doc.author.empty()) {
        oss << "Author: " << doc.author << "\n";
    }

    oss << "\n";

    // Format each element
    for (const auto& element : doc.elements) {
        oss << format_element(element);

        // Add blank line after paragraphs and headings
        if (element.type == ContentElement::Type::PARAGRAPH ||
            element.type == ContentElement::Type::HEADING) {
            oss << "\n";
        }
    }

    return oss.str();
}

std::string PlainTextFormatter::get_name() const {
    return "Plain Text";
}

std::string PlainTextFormatter::get_extension() const {
    return ".txt";
}

// ============================================================================
// MARKDOWN FORMATTER IMPLEMENTATION
// ============================================================================

std::string MarkdownFormatter::escape(std::string_view text) const {
    /**
     * MARKDOWN SPECIAL CHARACTERS:
     * These characters have special meaning in Markdown and need escaping:
     * - * and _ for emphasis
     * - [ and ] for links
     * - ` for code
     * - # at start of line for headings
     * - > at start of line for blockquotes
     *
     * We escape by prefixing with backslash.
     * Note: This is a simplified escaper - production code would be more thorough.
     */

    std::string result;
    result.reserve(text.size() * 1.2);  // Slight overallocation for escapes

    for (char c : text) {
        switch (c) {
            case '*':
            case '_':
            case '[':
            case ']':
            case '`':
            case '#':
            case '>':
            case '\\':
                result += '\\';
                result += c;
                break;
            default:
                result += c;
                break;
        }
    }

    return result;
}

std::string MarkdownFormatter::format_element(const ContentElement& element) {
    /**
     * MARKDOWN FORMATTING RULES:
     * - Headings: # repeated for level (# = h1, ## = h2, etc.)
     * - Paragraphs: Plain text, blank line after
     * - Lists: - prefix (or * or +)
     * - Code: ``` with optional language
     * - Links: [text](url)
     * - Emphasis: *text* or _text_
     * - Strong: **text** or __text__
     */

    std::ostringstream oss;

    switch (element.type) {
        case ContentElement::Type::HEADING: {
            // Create heading with appropriate number of #
            std::string prefix(element.level, '#');
            oss << prefix << " " << element.content << "\n";
            break;
        }

        case ContentElement::Type::PARAGRAPH:
            oss << escape(element.content) << "\n";
            break;

        case ContentElement::Type::LIST_ITEM:
            oss << "- " << escape(element.content) << "\n";
            break;

        case ContentElement::Type::CODE:
            // Fenced code block with optional language
            oss << "```" << element.extra << "\n";
            oss << element.content << "\n";  // Don't escape code!
            oss << "```\n";
            break;

        case ContentElement::Type::LINK:
            // [display text](url)
            oss << "[" << escape(element.content) << "](" << element.extra << ")";
            break;

        case ContentElement::Type::EMPHASIS:
            oss << "*" << element.content << "*";  // Could also use _
            break;

        case ContentElement::Type::STRONG:
            oss << "**" << element.content << "**";  // Could also use __
            break;
    }

    return oss.str();
}

std::string MarkdownFormatter::format(const Document& doc) {
    /**
     * FORMAT COMPLETE DOCUMENT AS MARKDOWN:
     * 1. Title as H1 heading
     * 2. Author in italics (if present)
     * 3. Horizontal rule separator
     * 4. All content elements
     *
     * This produces GitHub-flavored Markdown (GFM).
     */

    std::ostringstream oss;

    // Document title as H1
    if (!doc.title.empty()) {
        oss << "# " << doc.title << "\n\n";
    }

    // Author in italics
    if (!doc.author.empty()) {
        oss << "*By " << doc.author << "*\n\n";
    }

    // Separator
    if (!doc.title.empty() || !doc.author.empty()) {
        oss << "---\n\n";
    }

    // Track if we're in a list (for proper spacing)
    bool in_list = false;

    // Format each element
    for (size_t i = 0; i < doc.elements.size(); ++i) {
        const auto& element = doc.elements[i];

        // Handle list boundaries
        bool is_list_item = (element.type == ContentElement::Type::LIST_ITEM);
        if (in_list && !is_list_item) {
            oss << "\n";  // End list with blank line
        }
        in_list = is_list_item;

        oss << format_element(element);

        // Add blank line after paragraphs, headings, and code blocks
        if (element.type == ContentElement::Type::PARAGRAPH ||
            element.type == ContentElement::Type::HEADING ||
            element.type == ContentElement::Type::CODE) {
            oss << "\n";
        }
    }

    return oss.str();
}

std::string MarkdownFormatter::get_name() const {
    return "Markdown (GFM)";
}

std::string MarkdownFormatter::get_extension() const {
    return ".md";
}

// ============================================================================
// HTML FORMATTER IMPLEMENTATION
// ============================================================================

HTMLFormatter::HTMLFormatter(bool include_wrapper, std::string css_class)
    : include_wrapper_(include_wrapper)
    , css_class_(std::move(css_class))
{
    /**
     * OPTIONS:
     * - include_wrapper: If true, output full HTML document with <!DOCTYPE>, etc.
     *                    If false, just output content elements (for embedding)
     * - css_class: Optional CSS class to add to the container div
     */
}

std::string HTMLFormatter::escape(std::string_view text) const {
    /**
     * HTML ESCAPING (CRITICAL FOR SECURITY!):
     * ----------------------------------------
     * HTML special characters must be escaped to prevent:
     * 1. XSS (Cross-Site Scripting) attacks
     * 2. Broken rendering from special characters
     *
     * Escape these characters:
     * - < becomes &lt;   (prevents tag injection)
     * - > becomes &gt;   (closes tag confusion)
     * - & becomes &amp;  (prevents entity injection)
     * - " becomes &quot; (in attribute values)
     * - ' becomes &#39;  (in attribute values)
     *
     * SECURITY WARNING:
     * Never output user input directly into HTML without escaping!
     * This is a primary vector for XSS attacks.
     */

    std::string result;
    result.reserve(text.size() * 1.2);

    for (char c : text) {
        switch (c) {
            case '<':  result += "&lt;";   break;
            case '>':  result += "&gt;";   break;
            case '&':  result += "&amp;";  break;
            case '"':  result += "&quot;"; break;
            case '\'': result += "&#39;";  break;
            default:   result += c;        break;
        }
    }

    return result;
}

std::string HTMLFormatter::format_element(const ContentElement& element) {
    /**
     * HTML FORMATTING RULES:
     * - Headings: <h1> through <h6>
     * - Paragraphs: <p>
     * - Lists: <li> (caller wraps in <ul>)
     * - Code: <pre><code>
     * - Links: <a href="...">
     * - Emphasis: <em>
     * - Strong: <strong>
     *
     * Note: We use semantic HTML5 elements for accessibility.
     */

    std::ostringstream oss;

    switch (element.type) {
        case ContentElement::Type::HEADING: {
            // <h1> through <h6>
            oss << "<h" << element.level << ">"
                << escape(element.content)
                << "</h" << element.level << ">\n";
            break;
        }

        case ContentElement::Type::PARAGRAPH:
            oss << "<p>" << escape(element.content) << "</p>\n";
            break;

        case ContentElement::Type::LIST_ITEM:
            oss << "<li>" << escape(element.content) << "</li>\n";
            break;

        case ContentElement::Type::CODE: {
            // Fenced code block with optional language class
            oss << "<pre>";
            if (!element.extra.empty()) {
                oss << "<code class=\"language-" << escape(element.extra) << "\">";
            } else {
                oss << "<code>";
            }
            oss << escape(element.content);  // Escape code content!
            oss << "</code></pre>\n";
            break;
        }

        case ContentElement::Type::LINK:
            // <a> tag with href attribute
            // Note: URL should also be escaped!
            oss << "<a href=\"" << escape(element.extra) << "\">"
                << escape(element.content)
                << "</a>";
            break;

        case ContentElement::Type::EMPHASIS:
            oss << "<em>" << escape(element.content) << "</em>";
            break;

        case ContentElement::Type::STRONG:
            oss << "<strong>" << escape(element.content) << "</strong>";
            break;
    }

    return oss.str();
}

std::string HTMLFormatter::format(const Document& doc) {
    /**
     * FORMAT COMPLETE DOCUMENT AS HTML:
     * 1. Optional DOCTYPE and <html> wrapper
     * 2. <head> with title and basic styles
     * 3. <body> with content
     * 4. Handle list grouping (consecutive <li> in <ul>)
     *
     * The output is valid HTML5.
     */

    std::ostringstream oss;

    // Start HTML document if wrapper requested
    if (include_wrapper_) {
        oss << "<!DOCTYPE html>\n";
        oss << "<html lang=\"en\">\n";
        oss << "<head>\n";
        oss << "  <meta charset=\"UTF-8\">\n";
        oss << "  <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n";

        if (!doc.title.empty()) {
            oss << "  <title>" << escape(doc.title) << "</title>\n";
        }

        // Basic styling
        oss << "  <style>\n";
        oss << "    body { font-family: -apple-system, sans-serif; line-height: 1.6; max-width: 800px; margin: 0 auto; padding: 20px; }\n";
        oss << "    pre { background: #f4f4f4; padding: 15px; overflow-x: auto; }\n";
        oss << "    code { font-family: 'Consolas', monospace; }\n";
        oss << "    h1, h2, h3 { color: #333; }\n";
        oss << "  </style>\n";
        oss << "</head>\n";
        oss << "<body>\n";
    }

    // Container div with optional CSS class
    if (!css_class_.empty()) {
        oss << "<div class=\"" << escape(css_class_) << "\">\n";
    }

    // Document header
    if (!doc.title.empty()) {
        oss << "<header>\n";
        oss << "  <h1>" << escape(doc.title) << "</h1>\n";
        if (!doc.author.empty()) {
            oss << "  <p class=\"author\"><em>By " << escape(doc.author) << "</em></p>\n";
        }
        oss << "</header>\n";
        oss << "<hr>\n";
    }

    // Main content
    oss << "<main>\n";

    // Track list grouping
    bool in_list = false;

    for (const auto& element : doc.elements) {
        bool is_list_item = (element.type == ContentElement::Type::LIST_ITEM);

        // Start/end list as needed
        if (is_list_item && !in_list) {
            oss << "<ul>\n";
            in_list = true;
        } else if (!is_list_item && in_list) {
            oss << "</ul>\n";
            in_list = false;
        }

        oss << format_element(element);
    }

    // Close any open list
    if (in_list) {
        oss << "</ul>\n";
    }

    oss << "</main>\n";

    // Close container
    if (!css_class_.empty()) {
        oss << "</div>\n";
    }

    // Close HTML document
    if (include_wrapper_) {
        oss << "</body>\n";
        oss << "</html>\n";
    }

    return oss.str();
}

std::string HTMLFormatter::get_name() const {
    return "HTML5";
}

std::string HTMLFormatter::get_extension() const {
    return ".html";
}

// ============================================================================
// DOCUMENT FORMATTER (CONTEXT) IMPLEMENTATION
// ============================================================================

DocumentFormatter::DocumentFormatter(std::unique_ptr<IFormattingStrategy> strategy)
    : strategy_(std::move(strategy))
{
    /**
     * The Context is initialized with a formatting strategy.
     * It owns the strategy exclusively via unique_ptr.
     */
}

void DocumentFormatter::set_strategy(std::unique_ptr<IFormattingStrategy> strategy) {
    /**
     * RUNTIME FORMAT SWITCHING:
     * Allows changing the output format after construction.
     *
     * Use cases:
     * - User selects export format
     * - Generate same content in multiple formats
     * - Preview in different formats
     */
    strategy_ = std::move(strategy);
}

std::string DocumentFormatter::format(const Document& doc) {
    if (!strategy_) {
        std::cerr << "No formatting strategy set!\n";
        return "";
    }

    std::cout << "================================\n";
    std::cout << std::format("Formatting with: {}\n", strategy_->get_name());
    std::cout << std::format("Output extension: {}\n", strategy_->get_extension());
    std::cout << "================================\n";

    return strategy_->format(doc);
}

void DocumentFormatter::display(const Document& doc) {
    /**
     * Format and print to console.
     * Useful for previewing output.
     */
    std::cout << format(doc);
}

std::string DocumentFormatter::get_extension() const {
    return strategy_ ? strategy_->get_extension() : "";
}

std::string DocumentFormatter::current_format() const {
    return strategy_ ? strategy_->get_name() : "None";
}
