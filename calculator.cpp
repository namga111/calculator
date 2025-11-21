#include <Application.h>
#include <Window.h>
#include <Button.h>
#include <TextControl.h>
#include <StringView.h>
#include <ListView.h>
#include <ScrollView.h>
#include <Message.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>

enum {
    MSG_B0 = 'B0', MSG_B1 = 'B1', MSG_B2 = 'B2', MSG_B3 = 'B3',
    MSG_B4 = 'B4', MSG_B5 = 'B5', MSG_B6 = 'B6', MSG_B7 = 'B7',
    MSG_B8 = 'B8', MSG_B9 = 'B9', MSG_DOT = 'DOT',

    MSG_ADD = 'ADD', MSG_SUB = 'SUB', MSG_MUL = 'MUL', MSG_DIV = 'DIV',
    MSG_EQL = 'EQL',

    MSG_RP = 'RP', MSG_LP = 'LP',
    MSG_ANS = 'ANS', MSG_DEL = 'DEL', MSG_AC = 'AC',
    MSG_POW = 'POW', MSG_SD = 'SD'
};

class CalcWindow : public BWindow {
public:
    CalcWindow();
    virtual void MessageReceived(BMessage* msg) override;

private:
    BTextControl* expression;
    BStringView* result;
    BListView* historyList;

    std::map<int32, const char*> keyMap;
    double lastResult;

    void CreateButton(const char* label, int32 msg,
                      float left, float top, float right, float bottom);

    double Evaluate(const char* expr);

    BString FormatResult(double value) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%.5f", value);

        int len = strlen(buf);

        while (len > 0 && buf[len - 1] == '0') {
            buf[len - 1] = '\0';
            len--;
        }

        if (len > 0 && buf[len - 1] == '.')
            buf[len - 1] = '\0';

        return BString(buf);
    }
};

CalcWindow::CalcWindow()
    : BWindow(BRect(100, 100, 500, 500),
              "Calculator",
              B_TITLED_WINDOW,
              B_QUIT_ON_WINDOW_CLOSE),
      lastResult(0.0)
{
    expression = new BTextControl(BRect(20, 20, 460, 50), "expr", "", "", nullptr);
    result = new BStringView(BRect(20, 70, 460, 90), "result", "0");

    AddChild(expression);
    AddChild(result);

    // Buttons
    CreateButton("DEL", MSG_DEL, 20, 100, 85, 130);
    CreateButton("AC",  MSG_AC, 110, 100, 175, 130);
    CreateButton("S<->D", MSG_SD, 200, 100, 265, 130);
    CreateButton("/", MSG_DIV, 290, 100, 355, 130);

    CreateButton("(", MSG_LP, 20, 140, 85, 170);
    CreateButton(")", MSG_RP, 110, 140, 175, 170);
    CreateButton("^", MSG_POW, 200, 140, 265, 170);
    CreateButton("*", MSG_MUL, 290, 140, 355, 170);

    CreateButton("7", MSG_B7, 20, 180, 85, 210);
    CreateButton("8", MSG_B8, 110, 180, 175, 210);
    CreateButton("9", MSG_B9, 200, 180, 265, 210);
    CreateButton("-", MSG_SUB, 290, 180, 355, 210);

    CreateButton("4", MSG_B4, 20, 220, 85, 250);
    CreateButton("5", MSG_B5, 110, 220, 175, 250);
    CreateButton("6", MSG_B6, 200, 220, 265, 250);
    CreateButton("+", MSG_ADD, 290, 220, 355, 250);

    CreateButton("1", MSG_B1, 20, 260, 85, 290);
    CreateButton("2", MSG_B2, 110, 260, 175, 290);
    CreateButton("3", MSG_B3, 200, 260, 265, 290);
    CreateButton("=", MSG_EQL, 290, 260, 355, 330);

    CreateButton("0", MSG_B0, 20, 300, 85, 330);
    CreateButton(".", MSG_DOT, 110, 300, 175, 330);
    CreateButton("Ans", MSG_ANS, 200, 300, 265, 330);

    // Key map
    keyMap[MSG_B0] = "0";
    keyMap[MSG_B1] = "1";
    keyMap[MSG_B2] = "2";
    keyMap[MSG_B3] = "3";
    keyMap[MSG_B4] = "4";
    keyMap[MSG_B5] = "5";
    keyMap[MSG_B6] = "6";
    keyMap[MSG_B7] = "7";
    keyMap[MSG_B8] = "8";
    keyMap[MSG_B9] = "9";

    keyMap[MSG_DOT] = ".";
    keyMap[MSG_LP] = "(";
    keyMap[MSG_RP] = ")";
    keyMap[MSG_ADD] = "+";
    keyMap[MSG_SUB] = "-";
    keyMap[MSG_MUL] = "*";
    keyMap[MSG_DIV] = "/";
    keyMap[MSG_POW] = "^";
}

void CalcWindow::MessageReceived(BMessage* msg) {
    BString expr(expression->Text());

    switch (msg->what) {
        case MSG_EQL: {
            double value = Evaluate(expr);
            lastResult = value;

            char buf[64];
            snprintf(buf, sizeof(buf), "%.4f", value);
            result->SetText(buf);
            break;
        }

        case MSG_DEL:
            if (expr.Length() > 0)
                expr.Remove(expr.Length() - 1, 1);
            expression->SetText(expr.String());
            break;

        case MSG_AC:
            expression->SetText("");
            result->SetText("0");
            break;

        case MSG_SD: {
            double val = atof(expr.String());
            char buf[64];
            snprintf(buf, sizeof(buf), "%.4f", val);
            expression->SetText(buf);
            break;
        }

        case MSG_ANS: {
            BString formatted = FormatResult(lastResult);
            expr << formatted;
            expression->SetText(expr.String());
            break;
        }

        default:
            if (keyMap.find(msg->what) != keyMap.end()) {
                expr << keyMap[msg->what];
                expression->SetText(expr.String());
            } else {
                BWindow::MessageReceived(msg);
            }
    }
}

void CalcWindow::CreateButton(const char* label, int32 msg,
                              float left, float top, float right, float bottom) {
    BButton* btn = new BButton(BRect(left, top, right, bottom),
                               label, label,
                               new BMessage(msg));
    AddChild(btn);
}

double CalcWindow::Evaluate(const char* expr) {
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "echo '%s' | bc -l", expr);

    FILE* pipe = popen(cmd, "r");
    if (!pipe) return 0;

    char output[64];
    fgets(output, sizeof(output), pipe);
    pclose(pipe);

    return atof(output);
}

class CalcApp : public BApplication {
public:
    CalcApp() : BApplication("application/x-vnd.Calculator") {}

    void ReadyToRun() override {
        CalcWindow* window = new CalcWindow();
        window->Show();
    }
};

int main() {
    CalcApp app;
    app.Run();
    return 0;
}

