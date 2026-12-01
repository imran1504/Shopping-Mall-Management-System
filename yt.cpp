#include <windows.h>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <cstdlib>

using namespace std;

// ================= PRODUCT AND CART =================

struct Product {
    int id;
    string name;
    string category;
    double price;
    int stock;
};

struct CartItem {
    int productIndex;
    int quantity;
};

vector<Product> products;
vector<CartItem> cart;

double totalSales = 0;
int nextID = 1;

string allBills = "No bills generated yet.\r\n";

// ================= WINDOW AND CONTROL HANDLES =================

HWND mainWindow;
HWND statusText;

HWND storeTitle, productList, cartList;
HWND quantityInput, addCartButton;
HWND removeCartButton, checkoutButton;

HWND adminTitle, passwordInput, loginButton;
HWND adminMessage, productNameInput;
HWND productPriceInput, productStockInput;
HWND productCategoryInput, addProductButton;
HWND inventoryList;

HWND categoryTitle, categoryInfo;
HWND billTitle, billInfo;

vector<HWND> storeControls;
vector<HWND> adminControls;
vector<HWND> categoryControls;
vector<HWND> billControls;

bool adminLoggedIn = false;
int currentPage = 0;

// ================= CONTROL IDs =================

#define ID_STORE 101
#define ID_ADMIN 102
#define ID_CATEGORIES 103
#define ID_BILLS 104

#define ID_PRODUCT_LIST 201
#define ID_CART_LIST 202
#define ID_QUANTITY 203
#define ID_ADD_CART 204
#define ID_REMOVE_CART 205
#define ID_CHECKOUT 206

#define ID_PASSWORD 301
#define ID_LOGIN 302
#define ID_PRODUCT_NAME 303
#define ID_PRODUCT_PRICE 304
#define ID_PRODUCT_STOCK 305
#define ID_PRODUCT_CATEGORY 306
#define ID_ADD_PRODUCT 307

// ================= GUI HELPERS =================

HWND makeControl(
    const char* text,
    const char* className,
    DWORD style,
    int x,
    int y,
    int width,
    int height,
    int id
) {
    HWND control = CreateWindowExA(
        0,
        className,
        text,
        WS_CHILD | WS_VISIBLE | style,
        x,
        y,
        width,
        height,
        mainWindow,
        (HMENU)(INT_PTR)id,
        GetModuleHandle(NULL),
        NULL
    );

    // Standard Windows font
    if (control) {
        SendMessageA(
            control,
            WM_SETFONT,
            (WPARAM)GetStockObject(DEFAULT_GUI_FONT),
            TRUE
        );
    }

    return control;
}

HWND makePageControl(
    vector<HWND>& page,
    const char* text,
    const char* className,
    DWORD style,
    int x,
    int y,
    int width,
    int height,
    int id = 0
) {
    HWND control = makeControl(
        text,
        className,
        style,
        x,
        y,
        width,
        height,
        id
    );

    if (control) {
        page.push_back(control);
    }

    return control;
}

void addToPage(vector<HWND>& page, HWND control) {
    if (control) {
        page.push_back(control);
    }
}

void setStatus(const string& message) {
    if (statusText) {
        SetWindowTextA(statusText, message.c_str());
    }
}

// ================= MONEY FORMAT =================

string money(double amount) {
    stringstream ss;

    ss << fixed << setprecision(2) << amount;

    return ss.str();
}

// ================= GET INPUT =================

string getInput(HWND control) {
    char buffer[256] = {0};

    GetWindowTextA(
        control,
        buffer,
        sizeof(buffer)
    );

    return string(buffer);
}

int getNumber(HWND control) {
    string value = getInput(control);

    if (value.empty()) {
        return 0;
    }

    return atoi(value.c_str());
}

double getDecimal(HWND control) {
    string value = getInput(control);

    if (value.empty()) {
        return 0;
    }

    return atof(value.c_str());
}

// ================= ADD PRODUCT DATA =================

void addProductData(
    const string& name,
    const string& category,
    double price,
    int stock
) {
    Product p;

    p.id = nextID++;
    p.name = name;
    p.category = category;
    p.price = price;
    p.stock = stock;

    products.push_back(p);
}

// ================= UPDATE PRODUCT LIST =================

void updateProducts() {

    if (!productList) {
        return;
    }

    SendMessageA(
        productList,
        LB_RESETCONTENT,
        0,
        0
    );

    for (int i = 0; i < (int)products.size(); i++) {

        if (products[i].stock <= 0) {
            continue;
        }

        string line =
            "ID: " + to_string(products[i].id) +
            "  |  " + products[i].name +
            "  |  " + products[i].category +
            "  |  Rs. " + money(products[i].price) +
            "  |  Stock: " + to_string(products[i].stock);

        SendMessageA(
            productList,
            LB_ADDSTRING,
            0,
            (LPARAM)line.c_str()
        );
    }
}

// ================= UPDATE CART =================

void updateCart() {

    if (!cartList) {
        return;
    }

    SendMessageA(
        cartList,
        LB_RESETCONTENT,
        0,
        0
    );

    double total = 0;

    for (int i = 0; i < (int)cart.size(); i++) {

        int index = cart[i].productIndex;

        if (index < 0 || index >= (int)products.size()) {
            continue;
        }

        double amount =
            products[index].price * cart[i].quantity;

        total += amount;

        string line =
            products[index].name +
            "  |  Qty: " + to_string(cart[i].quantity) +
            "  |  Rs. " + money(amount);

        SendMessageA(
            cartList,
            LB_ADDSTRING,
            0,
            (LPARAM)line.c_str()
        );
    }

    setStatus(
        "Shopping Cart Total: Rs. " + money(total)
    );
}

// ================= INVENTORY REPORT =================

void updateInventory() {

    if (!inventoryList) {
        return;
    }

    string report;

    for (int i = 0; i < (int)products.size(); i++) {

        report +=
            "ID: " + to_string(products[i].id) +
            "  |  " + products[i].name +
            "  |  " + products[i].category +
            "  |  Rs. " + money(products[i].price) +
            "  |  Stock: " + to_string(products[i].stock) +
            "\r\n";
    }

    if (report.empty()) {
        report = "No products available.";
    }

    SetWindowTextA(
        inventoryList,
        report.c_str()
    );
}

// ================= CATEGORY REPORT =================

void updateCategories() {

    if (!categoryInfo) {
        return;
    }

    int male = 0;
    int female = 0;
    int child = 0;

    for (int i = 0; i < (int)products.size(); i++) {

        if (products[i].category == "Male") {
            male++;
        }
        else if (products[i].category == "Female") {
            female++;
        }
        else if (products[i].category == "Child") {
            child++;
        }
    }

    string report =
        "SHOPPING CATEGORIES\r\n"
        "============================\r\n\r\n"
        "Male Products: " + to_string(male) +
        "\r\nFemale Products: " + to_string(female) +
        "\r\nChild Products: " + to_string(child) +
        "\r\n\r\nTotal Product Types: " +
        to_string(products.size());

    SetWindowTextA(
        categoryInfo,
        report.c_str()
    );
}

// ================= BILL REPORT =================

void updateBills() {

    if (!billInfo) {
        return;
    }

    string report =
        "SALES REPORT\r\n"
        "============================\r\n\r\n"
        "Total Sales: Rs. " + money(totalSales) +
        "\r\n\r\nBILL HISTORY\r\n"
        "============================\r\n\r\n" +
        allBills;

    SetWindowTextA(
        billInfo,
        report.c_str()
    );
}

// ================= PAGE NAVIGATION =================

void openPage(int page) {

    currentPage = page;

    vector<HWND>* pages[] = {
        &storeControls,
        &adminControls,
        &categoryControls,
        &billControls
    };

    for (int p = 0; p < 4; p++) {

        for (int i = 0; i < (int)pages[p]->size(); i++) {

            ShowWindow(
                (*pages[p])[i],
                SW_HIDE
            );
        }
    }

    if (page < 0 || page > 3) {
        return;
    }

    for (int i = 0; i < (int)pages[page]->size(); i++) {

        ShowWindow(
            (*pages[page])[i],
            SW_SHOW
        );
    }

    if (page == 0) {

        updateProducts();
        updateCart();

        setStatus("Customer Panel");
    }
    else if (page == 1) {

        updateInventory();

        setStatus("Admin Panel");
    }
    else if (page == 2) {

        updateCategories();

        setStatus("Product Categories");
    }
    else {

        updateBills();

        setStatus("Bills and Sales Reports");
    }
}

// ================= ADD TO CART =================

void addToCart() {

    int selected = (int)SendMessageA(
        productList,
        LB_GETCURSEL,
        0,
        0
    );

    if (selected == LB_ERR) {

        MessageBoxA(
            mainWindow,
            "Please select a product first.",
            "Shopping Mall",
            MB_OK | MB_ICONWARNING
        );

        return;
    }

    int quantity = getNumber(quantityInput);

    if (quantity <= 0) {

        MessageBoxA(
            mainWindow,
            "Enter a valid quantity.",
            "Invalid Quantity",
            MB_OK | MB_ICONWARNING
        );

        return;
    }

    int actualIndex = -1;
    int visibleCount = 0;

    for (int i = 0; i < (int)products.size(); i++) {

        if (products[i].stock > 0) {

            if (visibleCount == selected) {

                actualIndex = i;
                break;
            }

            visibleCount++;
        }
    }

    if (actualIndex == -1) {
        return;
    }

    if (quantity > products[actualIndex].stock) {

        MessageBoxA(
            mainWindow,
            "Not enough stock available.",
            "Stock Error",
            MB_OK | MB_ICONWARNING
        );

        return;
    }

    bool found = false;

    for (int i = 0; i < (int)cart.size(); i++) {

        if (cart[i].productIndex == actualIndex) {

            if (
                cart[i].quantity + quantity >
                products[actualIndex].stock
            ) {

                MessageBoxA(
                    mainWindow,
                    "Requested quantity exceeds available stock.",
                    "Stock Error",
                    MB_OK | MB_ICONWARNING
                );

                return;
            }

            cart[i].quantity += quantity;

            found = true;

            break;
        }
    }

    if (!found) {

        CartItem item;

        item.productIndex = actualIndex;
        item.quantity = quantity;

        cart.push_back(item);
    }

    updateCart();

    setStatus("Product added to cart.");
}

// ================= REMOVE FROM CART =================

void removeCartItem() {

    int selected = (int)SendMessageA(
        cartList,
        LB_GETCURSEL,
        0,
        0
    );

    if (selected == LB_ERR) {

        MessageBoxA(
            mainWindow,
            "Select a cart item to remove.",
            "Shopping Mall",
            MB_OK | MB_ICONWARNING
        );

        return;
    }

    if (selected >= 0 && selected < (int)cart.size()) {

        cart.erase(
            cart.begin() + selected
        );
    }

    updateCart();

    setStatus("Cart item removed.");
}

// ================= CHECKOUT AND BILL =================

void checkout() {

    if (cart.empty()) {

        MessageBoxA(
            mainWindow,
            "Your cart is empty.",
            "Checkout",
            MB_OK | MB_ICONWARNING
        );

        return;
    }

    double total = 0;

    string bill =
        "\r\n========== SHOPPING MALL ==========\r\n";

    bill += "             CUSTOMER BILL\r\n";

    bill += "===================================\r\n";

    for (int i = 0; i < (int)cart.size(); i++) {

        int index = cart[i].productIndex;

        if (index < 0 || index >= (int)products.size()) {
            continue;
        }

        double amount =
            products[index].price * cart[i].quantity;

        total += amount;

        bill += products[index].name;

        bill +=
            " | Qty: " + to_string(cart[i].quantity);

        bill +=
            " | Rs. " + money(amount) + "\r\n";

        products[index].stock -= cart[i].quantity;
    }

    bill += "-----------------------------------\r\n";

    bill += "TOTAL: Rs. " + money(total);

    bill += "\r\n===================================\r\n";

    bill += "        THANK YOU FOR SHOPPING!\r\n";

    totalSales += total;

    allBills += bill;

    MessageBoxA(
        mainWindow,
        bill.c_str(),
        "Shopping Mall - Customer Bill",
        MB_OK | MB_ICONINFORMATION
    );

    cart.clear();

    updateProducts();
    updateCart();
    updateInventory();
    updateBills();
    updateCategories();

    setStatus("Checkout completed. Stock updated.");

    openPage(3);
}

// ================= ADMIN LOGIN =================

void adminLogin() {

    string password = getInput(passwordInput);

    if (password == "admin123") {

        adminLoggedIn = true;

        SetWindowTextA(
            adminMessage,
            "Admin login successful. You can manage products."
        );

        EnableWindow(productNameInput, TRUE);
        EnableWindow(productPriceInput, TRUE);
        EnableWindow(productStockInput, TRUE);
        EnableWindow(productCategoryInput, TRUE);
        EnableWindow(addProductButton, TRUE);

        setStatus("Admin successfully logged in.");
    }
    else {

        MessageBoxA(
            mainWindow,
            "Incorrect admin password.",
            "Login Failed",
            MB_OK | MB_ICONERROR
        );

        SetWindowTextA(passwordInput, "");
    }
}

// ================= ADMIN ADD PRODUCT =================

void adminAddProduct() {

    if (!adminLoggedIn) {

        MessageBoxA(
            mainWindow,
            "Please login as admin first.",
            "Access Denied",
            MB_OK | MB_ICONWARNING
        );

        return;
    }

    string name = getInput(productNameInput);

    double price = getDecimal(productPriceInput);

    int stock = getNumber(productStockInput);

    int categoryIndex = (int)SendMessageA(
        productCategoryInput,
        CB_GETCURSEL,
        0,
        0
    );

    if (
        name.empty() ||
        price <= 0 ||
        stock < 0 ||
        categoryIndex == CB_ERR
    ) {

        MessageBoxA(
            mainWindow,
            "Enter valid product details.",
            "Invalid Details",
            MB_OK | MB_ICONWARNING
        );

        return;
    }

    string category;

    if (categoryIndex == 0) {
        category = "Male";
    }
    else if (categoryIndex == 1) {
        category = "Female";
    }
    else {
        category = "Child";
    }

    addProductData(
        name,
        category,
        price,
        stock
    );

    SetWindowTextA(productNameInput, "");
    SetWindowTextA(productPriceInput, "");
    SetWindowTextA(productStockInput, "");

    updateProducts();
    updateInventory();
    updateCategories();

    MessageBoxA(
        mainWindow,
        "Product added successfully.",
        "Admin Panel",
        MB_OK | MB_ICONINFORMATION
    );

    setStatus("New product added.");
}

// ================= CREATE NEAT GUI =================

void createGUI(HWND hwnd) {

    mainWindow = hwnd;

    // SIDEBAR

    makeControl(
        "SHOPPING MALL",
        "STATIC",
        SS_CENTER | SS_CENTERIMAGE,
        20, 18, 180, 48, 0
    );

    makeControl(
        "CUSTOMER PANEL",
        "BUTTON",
        BS_PUSHBUTTON,
        20, 95, 180, 42, ID_STORE
    );

    makeControl(
        "ADMIN PANEL",
        "BUTTON",
        BS_PUSHBUTTON,
        20, 148, 180, 42, ID_ADMIN
    );

    makeControl(
        "CATEGORIES",
        "BUTTON",
        BS_PUSHBUTTON,
        20, 201, 180, 42, ID_CATEGORIES
    );

    makeControl(
        "BILLS / REPORTS",
        "BUTTON",
        BS_PUSHBUTTON,
        20, 254, 180, 42, ID_BILLS
    );

    // BOTTOM STATUS

    statusText = makeControl(
        "Welcome to Shopping Mall",
        "STATIC",
        SS_LEFT | SS_CENTERIMAGE,
        235, 680, 850, 28, 0
    );

    // ================= CUSTOMER PAGE =================

    storeTitle = makePageControl(
        storeControls,
        "CUSTOMER SHOPPING PANEL",
        "STATIC",
        SS_CENTER | SS_CENTERIMAGE,
        235, 22, 850, 42
    );

    makePageControl(
        storeControls,
        "AVAILABLE PRODUCTS",
        "BUTTON",
        BS_GROUPBOX,
        235, 78, 500, 405
    );

    makePageControl(
        storeControls,
        "YOUR SHOPPING CART",
        "BUTTON",
        BS_GROUPBOX,
        755, 78, 330, 405
    );

    makePageControl(
        storeControls,
        "Select a product from the list:",
        "STATIC",
        SS_LEFT | SS_CENTERIMAGE,
        255, 105, 450, 24
    );

    productList = makePageControl(
        storeControls,
        "",
        "LISTBOX",
        LBS_NOTIFY | WS_VSCROLL |
        WS_BORDER | LBS_NOINTEGRALHEIGHT,
        255, 135, 460, 260,
        ID_PRODUCT_LIST
    );

    makePageControl(
        storeControls,
        "Quantity",
        "STATIC",
        SS_LEFT | SS_CENTERIMAGE,
        255, 415, 75, 28
    );

    quantityInput = makePageControl(
        storeControls,
        "1",
        "EDIT",
        ES_AUTOHSCROLL | WS_BORDER,
        330, 415, 75, 28,
        ID_QUANTITY
    );

    addCartButton = makePageControl(
        storeControls,
        "ADD TO CART",
        "BUTTON",
        BS_PUSHBUTTON,
        420, 410, 145, 38,
        ID_ADD_CART
    );

    cartList = makePageControl(
        storeControls,
        "",
        "LISTBOX",
        LBS_NOTIFY | WS_VSCROLL |
        WS_BORDER | LBS_NOINTEGRALHEIGHT,
        775, 110, 290, 285,
        ID_CART_LIST
    );

    removeCartButton = makePageControl(
        storeControls,
        "REMOVE ITEM",
        "BUTTON",
        BS_PUSHBUTTON,
        775, 415, 130, 38,
        ID_REMOVE_CART
    );

    checkoutButton = makePageControl(
        storeControls,
        "CHECKOUT",
        "BUTTON",
        BS_PUSHBUTTON,
        925, 415, 140, 38,
        ID_CHECKOUT
    );

    // ================= ADMIN PAGE =================

    adminTitle = makePageControl(
        adminControls,
        "ADMIN MANAGEMENT PANEL",
        "STATIC",
        SS_CENTER | SS_CENTERIMAGE,
        235, 22, 850, 42
    );

    makePageControl(
        adminControls,
        "ADMIN LOGIN",
        "BUTTON",
        BS_GROUPBOX,
        245, 78, 820, 105
    );

    makePageControl(
        adminControls,
        "Admin Password",
        "STATIC",
        SS_LEFT | SS_CENTERIMAGE,
        270, 112, 130, 28
    );

    passwordInput = makePageControl(
        adminControls,
        "",
        "EDIT",
        ES_PASSWORD | ES_AUTOHSCROLL | WS_BORDER,
        410, 112, 220, 28,
        ID_PASSWORD
    );

    loginButton = makePageControl(
        adminControls,
        "LOGIN",
        "BUTTON",
        BS_PUSHBUTTON,
        650, 108, 120, 36,
        ID_LOGIN
    );

    adminMessage = makePageControl(
        adminControls,
        "Please login to manage products.",
        "STATIC",
        SS_LEFT | SS_CENTERIMAGE,
        790, 108, 245, 40
    );

    makePageControl(
        adminControls,
        "ADD NEW PRODUCT",
        "BUTTON",
        BS_GROUPBOX,
        245, 198, 390, 390
    );

    makePageControl(
        adminControls,
        "Product Name",
        "STATIC",
        SS_LEFT | SS_CENTERIMAGE,
        270, 240, 125, 28
    );

    productNameInput = makePageControl(
        adminControls,
        "",
        "EDIT",
        ES_AUTOHSCROLL | WS_BORDER,
        400, 240, 205, 28,
        ID_PRODUCT_NAME
    );

    makePageControl(
        adminControls,
        "Price (Rs.)",
        "STATIC",
        SS_LEFT | SS_CENTERIMAGE,
        270, 292, 125, 28
    );

    productPriceInput = makePageControl(
        adminControls,
        "",
        "EDIT",
        ES_AUTOHSCROLL | WS_BORDER,
        400, 292, 205, 28,
        ID_PRODUCT_PRICE
    );

    makePageControl(
        adminControls,
        "Stock Quantity",
        "STATIC",
        SS_LEFT | SS_CENTERIMAGE,
        270, 344, 125, 28
    );

    productStockInput = makePageControl(
        adminControls,
        "",
        "EDIT",
        ES_AUTOHSCROLL | WS_BORDER,
        400, 344, 205, 28,
        ID_PRODUCT_STOCK
    );

    makePageControl(
        adminControls,
        "Category",
        "STATIC",
        SS_LEFT | SS_CENTERIMAGE,
        270, 396, 125, 28
    );

    productCategoryInput = makePageControl(
        adminControls,
        "",
        "COMBOBOX",
        CBS_DROPDOWNLIST | WS_VSCROLL,
        400, 396, 205, 150,
        ID_PRODUCT_CATEGORY
    );

    SendMessageA(
        productCategoryInput,
        CB_ADDSTRING,
        0,
        (LPARAM)"Male"
    );

    SendMessageA(
        productCategoryInput,
        CB_ADDSTRING,
        0,
        (LPARAM)"Female"
    );

    SendMessageA(
        productCategoryInput,
        CB_ADDSTRING,
        0,
        (LPARAM)"Child"
    );

    SendMessageA(
        productCategoryInput,
        CB_SETCURSEL,
        0,
        0
    );

    addProductButton = makePageControl(
        adminControls,
        "ADD NEW PRODUCT",
        "BUTTON",
        BS_PUSHBUTTON,
        400, 465, 205, 42,
        ID_ADD_PRODUCT
    );

    makePageControl(
        adminControls,
        "INVENTORY REPORT",
        "BUTTON",
        BS_GROUPBOX,
        655, 198, 410, 390
    );

    inventoryList = makePageControl(
        adminControls,
        "",
        "EDIT",
        ES_MULTILINE | ES_READONLY |
        ES_AUTOVSCROLL | WS_VSCROLL |
        WS_HSCROLL | WS_BORDER,
        675, 230, 370, 335,
        0
    );

    // DISABLE ADMIN PRODUCT FIELDS UNTIL LOGIN

    EnableWindow(productNameInput, FALSE);
    EnableWindow(productPriceInput, FALSE);
    EnableWindow(productStockInput, FALSE);
    EnableWindow(productCategoryInput, FALSE);
    EnableWindow(addProductButton, FALSE);

    // ================= CATEGORY PAGE =================

    categoryTitle = makePageControl(
        categoryControls,
        "PRODUCT CATEGORIES",
        "STATIC",
        SS_CENTER | SS_CENTERIMAGE,
        235, 22, 850, 42
    );

    makePageControl(
        categoryControls,
        "CATEGORY SUMMARY",
        "BUTTON",
        BS_GROUPBOX,
        350, 105, 620, 390
    );

    categoryInfo = makePageControl(
        categoryControls,
        "",
        "EDIT",
        ES_MULTILINE | ES_READONLY | WS_BORDER,
        375, 145, 570, 315,
        0
    );

    // ================= BILL / REPORT PAGE =================

    billTitle = makePageControl(
        billControls,
        "BILLS AND SALES REPORT",
        "STATIC",
        SS_CENTER | SS_CENTERIMAGE,
        235, 22, 850, 42
    );

    makePageControl(
        billControls,
        "SALES AND BILL HISTORY",
        "BUTTON",
        BS_GROUPBOX,
        275, 85, 770, 535
    );

    billInfo = makePageControl(
        billControls,
        "",
        "EDIT",
        ES_MULTILINE | ES_READONLY |
        ES_AUTOVSCROLL | WS_VSCROLL |
        WS_HSCROLL | WS_BORDER,
        300, 120, 720, 470,
        0
    );

    // ================= INITIAL PRODUCTS =================

    addProductData(
        "T-Shirt",
        "Male",
        1200,
        20
    );

    addProductData(
        "Jeans",
        "Male",
        2500,
        15
    );

    addProductData(
        "Dress",
        "Female",
        3500,
        10
    );

    addProductData(
        "Handbag",
        "Female",
        2200,
        12
    );

    addProductData(
        "Kids Shirt",
        "Child",
        900,
        18
    );

    addProductData(
        "Kids Shoes",
        "Child",
        1800,
        8
    );

    updateProducts();
    updateCart();
    updateInventory();
    updateCategories();
    updateBills();

    openPage(0);
}

// ================= WINDOW PROCEDURE =================

LRESULT CALLBACK WindowProcedure(
    HWND hwnd,
    UINT message,
    WPARAM wParam,
    LPARAM lParam
) {

    switch (message) {

        case WM_CREATE:

            createGUI(hwnd);

            return 0;

        case WM_COMMAND: {

            int id = LOWORD(wParam);

            if (id == ID_STORE) {
                openPage(0);
            }
            else if (id == ID_ADMIN) {
                openPage(1);
            }
            else if (id == ID_CATEGORIES) {
                openPage(2);
            }
            else if (id == ID_BILLS) {
                openPage(3);
            }
            else if (id == ID_ADD_CART) {
                addToCart();
            }
            else if (id == ID_REMOVE_CART) {
                removeCartItem();
            }
            else if (id == ID_CHECKOUT) {
                checkout();
            }
            else if (id == ID_LOGIN) {
                adminLogin();
            }
            else if (id == ID_ADD_PRODUCT) {
                adminAddProduct();
            }

            return 0;
        }

        case WM_DESTROY:

            PostQuitMessage(0);

            return 0;
    }

    return DefWindowProcA(
        hwnd,
        message,
        wParam,
        lParam
    );
}

// ================= MAIN WINDOWS APPLICATION =================

int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    LPSTR lpCmdLine,
    int nCmdShow
) {

    WNDCLASSA wc = {};

    wc.lpfnWndProc = WindowProcedure;

    wc.hInstance = hInstance;

    wc.lpszClassName = "ShoppingMallWindow";

    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);

    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    if (!RegisterClassA(&wc)) {

        MessageBoxA(
            NULL,
            "Window registration failed.",
            "Error",
            MB_OK | MB_ICONERROR
        );

        return 0;
    }

    mainWindow = CreateWindowExA(
        0,
        "ShoppingMallWindow",
        "Shopping Mall Management System",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        1140,
        790,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (!mainWindow) {

        MessageBoxA(
            NULL,
            "Window creation failed.",
            "Error",
            MB_OK | MB_ICONERROR
        );

        return 0;
    }

    ShowWindow(
        mainWindow,
        nCmdShow
    );

    UpdateWindow(mainWindow);

    MSG msg;

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {

        TranslateMessage(&msg);

        DispatchMessageA(&msg);
    }

    return (int)msg.wParam;
}