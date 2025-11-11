// Inventory Management System (Array + Hash Table) with ANSI Colors
// Language: C (C99)
// Platform: macOS (works on Linux & Windows 10+ too)
// Author: Your Name
// Features: Insert, Delete, Search, Update, List Items
// Data Structures: Dynamic Array + Hash Table (Open Addressing)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ========== ANSI COLOR CODES ========== */
#define RESET       "\x1b[0m"
#define BOLD        "\x1b[1m"
#define UNDERLINE   "\x1b[4m"

#define RED         "\x1b[31m"
#define GREEN       "\x1b[32m"
#define YELLOW      "\x1b[33m"
#define BLUE        "\x1b[34m"
#define MAGENTA     "\x1b[35m"
#define CYAN        "\x1b[36m"
#define WHITE       "\x1b[37m"

/* ========== STRUCTURES ========== */
typedef struct {
    char sku[32];
    char name[64];
    int  quantity;
    double price;
} Item;

/* ---------- Dynamic Array ---------- */
typedef struct {
    Item *data;
    size_t size;
    size_t capacity;
} ItemArray;

static void arr_init(ItemArray *a) {
    a->size = 0;
    a->capacity = 8;
    a->data = malloc(a->capacity * sizeof(Item));
}

static void arr_reserve(ItemArray *a, size_t need) {
    if (need <= a->capacity) return;
    size_t cap = a->capacity;
    while (cap < need) cap <<= 1;
    a->data = realloc(a->data, cap * sizeof(Item));
    a->capacity = cap;
}

static int arr_push(ItemArray *a, const Item *it) {
    arr_reserve(a, a->size + 1);
    a->data[a->size] = *it;
    return (int)(a->size++);
}

/* ---------- Hash Table ---------- */
typedef enum { HT_EMPTY=0, HT_OCCUPIED=1, HT_DELETED=2 } SlotState;

typedef struct {
    char *key;
    int index;
    SlotState state;
} HTSlot;

typedef struct {
    HTSlot *slots;
    size_t capacity;
    size_t size;
    size_t tombstones;
} HashTable;

static unsigned long djb2(const char *s) {
    unsigned long h = 5381;
    int c;
    while ((c = * (const unsigned char*)s++))
        h = ((h << 5) + h) + c;
    return h;
}

static void ht_init(HashTable *ht) {
    ht->capacity = 16;
    ht->size = ht->tombstones = 0;
    ht->slots = calloc(ht->capacity, sizeof(HTSlot));
}

static int ht_find(const HashTable *ht, const char *key) {
    unsigned long h = djb2(key);
    size_t i = h % ht->capacity;
    size_t start = i;
    while (1) {
        HTSlot s = ht->slots[i];
        if (s.state == HT_EMPTY) return -1;
        if (s.state == HT_OCCUPIED && strcmp(s.key, key) == 0) return (int)i;
        i = (i + 1) % ht->capacity;
        if (i == start) return -1;
    }
}

static void ht_insert(HashTable *ht, const char *key, int index);

static void ht_rehash(HashTable *ht, size_t newcap) {
    HashTable nht;
    nht.capacity = newcap;
    nht.size = nht.tombstones = 0;
    nht.slots = calloc(nht.capacity, sizeof(HTSlot));

    for (size_t i=0; i<ht->capacity; i++) {
        if (ht->slots[i].state == HT_OCCUPIED)
            ht_insert(&nht, ht->slots[i].key, ht->slots[i].index);
    }

    for (size_t i=0; i<ht->capacity; i++) {
        if (ht->slots[i].state == HT_OCCUPIED) free(ht->slots[i].key);
    }
    free(ht->slots);
    *ht = nht;
}

static void ht_insert(HashTable *ht, const char *key, int index) {
    double load = (double)(ht->size + ht->tombstones) / ht->capacity;
    if (load > 0.7) ht_rehash(ht, ht->capacity * 2);

    unsigned long h = djb2(key);
    size_t i = h % ht->capacity;
    while (1) {
        HTSlot *s = &ht->slots[i];
        if (s->state != HT_OCCUPIED) {
            s->key = strdup(key);
            s->index = index;
            s->state = HT_OCCUPIED;
            ht->size++;
            return;
        } else if (strcmp(s->key, key) == 0) {
            s->index = index;
            return;
        }
        i = (i + 1) % ht->capacity;
    }
}

static int ht_remove(HashTable *ht, const char *key) {
    int pos = ht_find(ht, key);
    if (pos < 0) return 0;
    HTSlot *s = &ht->slots[pos];
    free(s->key);
    s->key = NULL;
    s->index = -1;
    s->state = HT_DELETED;
    ht->size--;
    ht->tombstones++;
    return 1;
}

/* ---------- Inventory ---------- */
typedef struct {
    ItemArray items;
    HashTable map;
} Inventory;

static void inv_init(Inventory *inv) {
    arr_init(&inv->items);
    ht_init(&inv->map);
}

static int inv_has_sku(Inventory *inv, const char *sku) {
    return ht_find(&inv->map, sku) >= 0;
}

static int inv_insert(Inventory *inv, const Item *it) {
    if (inv_has_sku(inv, it->sku)) {
        printf(RED "❌ SKU '%s' already exists.\n" RESET, it->sku);
        return 0;
    }
    int idx = arr_push(&inv->items, it);
    ht_insert(&inv->map, it->sku, idx);
    return 1;
}

static Item* inv_search(Inventory *inv, const char *sku) {
    int pos = ht_find(&inv->map, sku);
    if (pos < 0) return NULL;
    return &inv->items.data[inv->map.slots[pos].index];
}

static int inv_delete(Inventory *inv, const char *sku) {
    int pos = ht_find(&inv->map, sku);
    if (pos < 0) return 0;
    int idx = inv->map.slots[pos].index;

    size_t last = inv->items.size - 1;
    if ((size_t)idx != last) {
        inv->items.data[idx] = inv->items.data[last];
        int pos_moved = ht_find(&inv->map, inv->items.data[last].sku);
        if (pos_moved >= 0) inv->map.slots[pos_moved].index = idx;
    }

    inv->items.size--;
    ht_remove(&inv->map, sku);
    return 1;
}

static int inv_update(Inventory *inv, const char *sku, const char *new_name, int *new_qty, double *new_price) {
    Item *it = inv_search(inv, sku);
    if (!it) return 0;
    if (new_name && *new_name) strcpy(it->name, new_name);
    if (new_qty) it->quantity = *new_qty;
    if (new_price) it->price = *new_price;
    return 1;
}

static void inv_print_all(const Inventory *inv) {
    if (inv->items.size == 0) {
        printf(YELLOW "\n⚠️  Inventory is empty.\n\n" RESET);
        return;
    }

    printf(BOLD MAGENTA "\n%-12s | %-20s | %-8s | %-8s\n" RESET,
           "SKU", "Name", "Qty", "Price");
    printf(MAGENTA "--------------------------------------------------------------\n" RESET);
    for (size_t i=0;i<inv->items.size;i++) {
        const Item *it = &inv->items.data[i];
        printf(BLUE "%-12s" RESET " | " CYAN "%-20s" RESET " | "
               GREEN "%-8d" RESET " | " YELLOW "%-8.2f" RESET "\n",
               it->sku, it->name, it->quantity, it->price);
    }
    printf(MAGENTA "--------------------------------------------------------------\n" RESET);
    printf(BOLD WHITE "Total items: %zu\n\n" RESET, inv->items.size);
}

/* ---------- Utility ---------- */
static void trim_newline(char *s) {
    size_t n = strlen(s);
    if (n && (s[n-1]=='\n' || s[n-1]=='\r')) s[n-1]='\0';
}

static void read_line(const char *prompt, char *buf, size_t sz) {
    printf("%s", prompt);
    if (!fgets(buf, (int)sz, stdin)) { buf[0]='\0'; return; }
    trim_newline(buf);
}

static int read_int(const char *prompt) {
    char buf[64]; read_line(prompt, buf, sizeof(buf)); return atoi(buf);
}

static double read_double(const char *prompt) {
    char buf[64]; read_line(prompt, buf, sizeof(buf)); return atof(buf);
}

/* ---------- Menu ---------- */
static void menu() {
    printf(BOLD BLUE "\n=============================\n" RESET);
    printf(BOLD CYAN "  INVENTORY MANAGEMENT MENU\n" RESET);
    printf(BOLD BLUE "=============================\n" RESET);
    printf(GREEN "1. " RESET "Insert item\n");
    printf(GREEN "2. " RESET "Delete item by SKU\n");
    printf(GREEN "3. " RESET "Search item by SKU\n");
    printf(GREEN "4. " RESET "Update item by SKU\n");
    printf(GREEN "5. " RESET "List all items\n");
    printf(RED   "0. " RESET "Exit\n");
    printf(BOLD BLUE "=============================\n\n" RESET);
}

/* ---------- Main ---------- */
int main(void) {
    Inventory inv; inv_init(&inv);

    while (1) {
#ifdef __APPLE__
        system("clear");
#else
        system("cls");
#endif
        menu();

        int ch = read_int("Choose: ");
        if (ch == 0) break;

        if (ch == 1) {
            Item it;
            read_line("SKU (max 31 chars): ", it.sku, sizeof(it.sku));
            read_line("Name (max 63 chars): ", it.name, sizeof(it.name));
            it.quantity = read_int("Quantity: ");
            it.price = read_double("Price: ");
            if (inv_insert(&inv, &it))
                printf(GREEN "✅ Item inserted successfully!\n" RESET);
        }
        else if (ch == 2) {
            char sku[32];
            read_line("Enter SKU to delete: ", sku, sizeof(sku));
            if (inv_delete(&inv, sku))
                printf(GREEN "🗑️  Item deleted successfully.\n" RESET);
            else
                printf(RED "❌ SKU not found.\n" RESET);
        }
        else if (ch == 3) {
            char sku[32];
            read_line("Enter SKU to search: ", sku, sizeof(sku));
            Item *it = inv_search(&inv, sku);
            if (it) {
                printf(BOLD GREEN "\n✔ Item Found!\n" RESET);
                printf(BLUE "SKU: " RESET "%s\n", it->sku);
                printf(BLUE "Name: " RESET "%s\n", it->name);
                printf(BLUE "Quantity: " RESET "%d\n", it->quantity);
                printf(BLUE "Price: " RESET "%.2f\n\n", it->price);
            } else {
                printf(RED "❌ Item not found.\n" RESET);
            }
        }
        else if (ch == 4) {
            char sku[32]; read_line("Enter SKU to update: ", sku, sizeof(sku));
            Item *it = inv_search(&inv, sku);
            if (!it) { printf(RED "❌ SKU not found.\n" RESET); continue; }

            printf(YELLOW "Leave field blank to keep existing value.\n" RESET);
            char name[64];
            read_line("New name: ", name, sizeof(name));
            char qbuf[32]; read_line("New quantity: ", qbuf, sizeof(qbuf));
            char pbuf[32]; read_line("New price: ", pbuf, sizeof(pbuf));

            int *qptr = NULL, qtmp;
            double *pptr = NULL, ptmp;

            if (qbuf[0]) { qtmp = atoi(qbuf); qptr = &qtmp; }
            if (pbuf[0]) { ptmp = atof(pbuf); pptr = &ptmp; }

            if (inv_update(&inv, sku, name[0]?name:NULL, qptr, pptr))
                printf(GREEN "✅ Item updated successfully!\n" RESET);
        }
        else if (ch == 5) {
            inv_print_all(&inv);
        }
        else {
            printf(RED "❌ Invalid choice.\n" RESET);
        }

        printf(YELLOW "\nPress Enter to continue..." RESET);
        getchar();
    }

    printf(GREEN "\n👋 Exiting Inventory Management System. Goodbye!\n" RESET);
    return 0;
}
