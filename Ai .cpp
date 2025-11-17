#include <iostream>
#include <string>
#include <curl/curl.h>
#include "json.hpp"

using json = nlohmann::json;

// Write callback to capture API response
size_t WriteCallback(void* contents, size_t size, size_t nmemb, std::string* s) {
    size_t newLength = size * nmemb;
    s->append((char*)contents, newLength);
    return newLength;
}

int main() {

    std::string userInput;
    std::cout << "Enter text for AI analysis:\n> ";
    std::getline(std::cin, userInput);

    // JSON request body
    json body = {
        {"model", "gpt-4o-mini"},
        {"input",
            "Analyze this user message and respond ONLY in valid JSON:\n"
            "{\n"
            "  \"label\": \"support\" | \"dont_support\" | \"neutral\",\n"
            "  \"reason\": \"one short sentence\"\n"
            "}\n"
            "User message: \"" + userInput + "\""
        }
    };

    // Convert to string
    std::string requestBody = body.dump();

    // CURL setup
    CURL* curl = curl_easy_init();
    std::string responseString;

    if (curl) {
        struct curl_slist* headers = NULL;
        headers = curl_slist_append(headers, "Content-Type: application/json");

        std::string auth = "Authorization: Bearer YOUR_OPENAI_KEY_HERE";
        headers = curl_slist_append(headers, auth.c_str());

        curl_easy_setopt(curl, CURLOPT_URL, "https://api.openai.com/v1/responses");
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, requestBody.c_str());
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseString);

        CURLcode res = curl_easy_perform(curl);

        if (res != CURLE_OK) {
            std::cerr << "CURL ERROR: " << curl_easy_strerror(res) << std::endl;
            return 1;
        }

        curl_easy_cleanup(curl);
    }

    // Parse JSON
    try {
        json full = json::parse(responseString);

        std::string textOutput =
            full["output"][0]["content"][0]["text"].get<std::string>();

        json ai = json::parse(textOutput);

        std::cout << "\nAI RESULT\n";
        std::cout << "Label : " << ai["label"] << std::endl;
        std::cout << "Reason: " << ai["reason"] << std::endl;
    }
    catch (...) {
        std::cerr << "\nFailed to parse AI response.\n";
        std::cerr << "Raw response:\n" << responseString << std::endl;
    }

    return 0;
}