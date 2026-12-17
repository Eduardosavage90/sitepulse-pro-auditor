#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <regex>
#include <algorithm>

using namespace std;

string escape_json(const string& s) {
    string out;
    for (char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if ('\x00' <= c && c <= '\x1f') {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", (int)c);
                    out += buf;
                } else {
                    out += c;
                }
        }
    }
    return out;
}

string to_lower(string s) {
    transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "{\"error\": \"Missing HTML file path\"}" << endl;
        return 1;
    }

    ifstream file(argv[1], ios::binary);
    if (!file.is_open()) {
        cerr << "{\"error\": \"Could not open HTML file\"}" << endl;
        return 1;
    }

    string html((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    file.close();

    // Title
    string title = "";
    smatch m;
    regex title_rx("<title[^>]*>([\\s\\S]*?)</title>", regex_constants::icase);
    if (regex_search(html, m, title_rx)) {
        title = m[1].str();
    }

    // Meta Description
    string meta_desc = "";
    regex desc_rx("<meta[^>]*name=[\"']description[\"'][^>]*content=[\"']([^\"']*)[\"'][^>]*>", regex_constants::icase);
    if (regex_search(html, m, desc_rx)) {
        meta_desc = m[1].str();
    }

    // H1 count
    int h1_count = 0;
    regex h1_rx("<h1\\b[^>]*>", regex_constants::icase);
    auto h1_begin = sregex_iterator(html.begin(), html.end(), h1_rx);
    h1_count = distance(h1_begin, sregex_iterator());

    // Schema.org / JSON-LD (GEO / AI Search readiness)
    bool has_schema = (to_lower(html).find("application/ld+json") != string::npos);

    // Viewport (Mobile readiness)
    bool has_viewport = (to_lower(html).find("name=\"viewport\"") != string::npos || to_lower(html).find("name='viewport'") != string::npos);

    // Links extraction
    vector<string> links;
    regex href_rx("href=[\"']([^\"'#]+)[\"']", regex_constants::icase);
    auto l_begin = sregex_iterator(html.begin(), html.end(), href_rx);
    for (auto i = l_begin; i != sregex_iterator(); ++i) {
        string url = (*i)[1].str();
        if (find(links.begin(), links.end(), url) == links.end()) {
            links.push_back(url);
        }
    }

    // Images & missing alt check
    int total_imgs = 0;
    int missing_alt = 0;
    regex img_rx("<img\\b[^>]*>", regex_constants::icase);
    auto i_begin = sregex_iterator(html.begin(), html.end(), img_rx);
    for (auto i = i_begin; i != sregex_iterator(); ++i) {
        total_imgs++;
        string tag = to_lower((*i)[0].str());
        if (tag.find("alt=") == string::npos || tag.find("alt=\"\"") != string::npos || tag.find("alt=''") != string::npos) {
            missing_alt++;
        }
    }

    cout << "{\n";
    cout << "  \"title\": \"" << escape_json(title) << "\",\n";
    cout << "  \"meta_description\": \"" << escape_json(meta_desc) << "\",\n";
    cout << "  \"h1_count\": " << h1_count << ",\n";
    cout << "  \"has_schema\": " << (has_schema ? "true" : "false") << ",\n";
    cout << "  \"has_viewport\": " << (has_viewport ? "true" : "false") << ",\n";
    cout << "  \"total_images\": " << total_imgs << ",\n";
    cout << "  \"missing_alt_images\": " << missing_alt << ",\n";
    cout << "  \"total_links\": " << links.size() << ",\n";
    cout << "  \"links\": [";
    for (size_t i = 0; i < links.size(); ++i) {
        cout << "\"" << escape_json(links[i]) << "\"";
        if (i + 1 < links.size()) cout << ", ";
    }
    cout << "]\n";
    cout << "}" << endl;

    return 0;
}
