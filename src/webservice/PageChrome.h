#ifndef PAGE_CHROME_H
#define PAGE_CHROME_H

class PageChrome {
public:
    static constexpr const char *HEAD =
        "<!doctype html><html lang=en><meta charset=utf-8>"
        "<meta name=viewport content=\"width=device-width,initial-scale=1\">"
        "<title>Sparkplug</title>"
        "<style>"
        "body{background:#0a1a24;color:#9fdcf5;font:15px ui-monospace,Menlo,Consolas,monospace;"
        "max-width:44em;margin:1.5em auto;padding:0 1em}"
        "pre{color:#35b5ea;font-size:min(1.8vw,14px);line-height:1.15;margin:0}"
        "b,legend{color:#ff8a2a}"
        "p{color:#5f93ab}"
        "fieldset{border:1px solid #2a6f91;margin:1.2em 0;padding:.6em 1em;min-width:0}"
        "td{padding:.15em 1em .15em 0}"
        "input,select{background:#0a1a24;color:#ffd23f;border:0;border-bottom:1px dashed #2a6f91;"
        "font:inherit;width:min(11em,34vw)}"
        "a,button{color:#ffd23f;background:none;border:0;padding:0;margin-right:1.2em;font:inherit;display:inline-block;line-height:1.8;"
        "text-decoration:none;cursor:pointer}"
        "a:hover,button:hover{color:#fff}"
        ":focus-visible{outline:1px solid #ffd23f;outline-offset:2px}"
        "input[type=radio]{width:auto;margin-right:.6em}"
        "</style>"
        "<pre>\n"
        " ____    ____       _      ____    _  __  ____    _       _   _    ____ <b>  \\ | /</b>\n"
        "/ ___|  |  _ \\     / \\    |  _ \\  | |/ / |  _ \\  | |     | | | |  / ___|<b>  - * -</b>\n"
        "\\___ \\  | |_) |   / _ \\   | |_) | | ' /  | |_) | | |     | | | | | |  _ <b>  / | \\</b>\n"
        " ___) | |  __/   / ___ \\  |  _ &lt;  | . \\  |  __/  | |___  | |_| | | |_| |\n"
        "|____/  |_|     /_/   \\_\\ |_| \\_\\ |_|\\_\\ |_|     |_____|  \\___/   \\____|\n"
        "</pre>";
};

#endif //PAGE_CHROME_H
