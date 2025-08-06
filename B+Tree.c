#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define ORDER 9
#define SIZE 1000
#define MAX_RECORDS 10000

size_t totalNodeMemory = 0;
size_t totalUniNodeMemory = 0;

typedef struct UniNode {
    char university_name[100];
    double placement_score;
    struct UniNode* next;
} UniNode;

typedef struct Node {
    int isLeaf;
    int numKeys;
    char keys[ORDER - 1][100];
    struct Node* children[ORDER]; 
    struct Node* next;  
    UniNode* universityLists[ORDER -1];
} Node;

typedef struct {
    int id;
    char university_name[100];
    char department_name[100];
    double placement_score;
}UniPlacement;


Node* root = NULL;
UniPlacement UniPlacements[7010];
int recordSize = 0;
int splitCount = 0;
UniPlacement heap[SIZE];
int heapSize = 0;


int compareRecords(const void* a, const void* b) {
    const UniPlacement* ua = (const UniPlacement*)a;
    const UniPlacement* ub = (const UniPlacement*)b;
    int cmp = strcasecmp(ua->department_name, ub->department_name);
    if (cmp != 0) return cmp;
    return (ub->placement_score > ua->placement_score) - (ub->placement_score < ua->placement_score);
}

void heapifyMin(int index) {
    int smallest = index;
    int left = 2 * index + 1, right = 2 * index + 2;
    if (left < heapSize && compareRecords(&heap[left], &heap[smallest]) < 0) smallest = left;
    if (right < heapSize && compareRecords(&heap[right], &heap[smallest]) < 0) smallest = right;
    if (smallest != index) {
        UniPlacement temp = heap[index];
        heap[index] = heap[smallest];
        heap[smallest] = temp;
        heapifyMin(smallest);
    }
}

void buildHeap() {
    for (int i = heapSize / 2 - 1; i >= 0; i--) {
        heapifyMin(i);
    }
}

UniPlacement extractMin() {
    UniPlacement min = heap[0];
    heap[0] = heap[--heapSize];
    heapifyMin(0);
    return min;
}

int readRecord(FILE* fp, UniPlacement* up) {
    char line[512];
    if (!fgets(line, sizeof(line), fp)) return 0;

    char* token = strtok(line, ",");
    up->id = atoi(token);
    token = strtok(NULL, ",");
    strcpy(up->university_name, token);
    token = strtok(NULL, ",");
    strcpy(up->department_name, token);
    token = strtok(NULL, ",");
    up->placement_score = atof(token);
    return 1;
}

int replacementSelectionSort(const char* filename) {
    FILE* fp = fopen(filename, "r");
    if (!fp) { perror("Cannot open input file"); exit(1); }

    char line[512];
    fgets(line, sizeof(line), fp);

    int fileCount = 0;
    int totalRecords = 0;

    heapSize = 0;
    while (heapSize < SIZE && readRecord(fp, &heap[heapSize])) {
        heapSize++;
    }
    buildHeap();

    UniPlacement lastOutput = {0};
    char firstFile[32];
    sprintf(firstFile, "first_%d.csv", fileCount++);
    FILE* out = fopen(firstFile, "w");

    while (heapSize > 0) {
        UniPlacement min = extractMin();
        fprintf(out, "%d,%s,%s,%.5lf", min.id, min.university_name, min.department_name, min.placement_score);
        lastOutput = min;

        UniPlacement next;
        if (readRecord(fp, &next)) {
            if (compareRecords(&next, &lastOutput) >= 0) {
                heap[heapSize++] = next;
            } else {
                heap[heapSize++] = next;
            }
            buildHeap();
        } else if (heapSize == 0) {
            fclose(out);
        }
    }

    fclose(fp);
    return fileCount;
}


int cmpDepartments(const char* a, const char* b){
    return strcasecmp(a, b);
}


UniNode* insertSortedUni(UniNode* head, UniPlacement data){
    UniNode* newNode = (UniNode*)malloc(sizeof(UniNode));
    totalUniNodeMemory += sizeof(UniNode);
    strcpy(newNode->university_name, data.university_name);
    newNode ->placement_score = data.placement_score;
    newNode->next = NULL;

    if(!head || data.placement_score >= head->placement_score){
        newNode->next = head;
        return newNode;
    }

    UniNode* current = head;
    while(current ->next&&current->next->placement_score >= data.placement_score)
        current = current->next;
    
    newNode ->next = current->next;
    current->next = newNode;
    return head;
}

Node* createNode(int isLeaf) {
    Node* newNode = (Node*)malloc(sizeof(Node));
    totalNodeMemory += sizeof(Node);
    newNode->isLeaf = isLeaf;
    newNode->numKeys = 0;
    newNode->next = NULL;
    for (int i = 0; i < ORDER; i++) newNode->children[i] = NULL;
    for(int i = 0; i<ORDER -1;i++) newNode->universityLists[i] = NULL;
    return newNode;
}



void printTree(Node* node, int level) {
    if (!node) return;

    printf("Level %d [", level);
    for (int i = 0; i < node->numKeys; i++) {
        printf("%s", node->keys[i]);
        if (i != node->numKeys - 1) printf(" | ");
    }
    printf("]\n");

    if (!node->isLeaf) {
        for (int i = 0; i <= node->numKeys; i++)
            printTree(node->children[i], level + 1);
    }
}

void splitChild(Node* parent, int index) {
    splitCount++;
    Node* child = parent->children[index];
    Node* newChild = createNode(child->isLeaf);
    int mid = (ORDER - 1) / 2;

    newChild->numKeys = child ->numKeys - mid - 1;

    for (int i = 0; i < newChild->numKeys; i++){
        strcpy(newChild->keys[i], child->keys[mid+1+i]);
        
        if(child->isLeaf)
            newChild->universityLists[i] = child->universityLists[mid + 1 + i];
    }
        

    if (!child->isLeaf) {
        for (int i = 0; i <= newChild->numKeys; i++)
            newChild->children[i] = child->children[mid + 1 + i];
    }

    if (child->isLeaf) {
        newChild->next = child->next;
        child->next = newChild;
    }else{
        for(int i = 0; i<=newChild->numKeys; i++)
            newChild->children[i] = child ->children[mid+1+i];
    }

    child->numKeys = mid;

    for (int i = parent->numKeys; i > index; i--){
        strcpy(parent->keys[i], parent->keys[i-1]);
        parent->children[i + 1] = parent->children[i];
    }

    strcpy(parent->keys[index], child->keys[mid]);
    parent->children[index + 1] = newChild;
    parent->numKeys++;
}



void insertNonFull(Node* node, const char* department_name, UniPlacement data) {
    int i = node->numKeys - 1;

    if (node->isLeaf) {
        while (i >= 0 && cmpDepartments(department_name, node->keys[i]) < 0) i--;

        if (i >= 0 && cmpDepartments(department_name, node->keys[i]) == 0){
            node->universityLists[i] = insertSortedUni(node->universityLists[i], data);
            return;
        }

        for(int j = node->numKeys; j > i+1; j--){
            strcpy(node->keys[j], node->keys[j-1]);
            node->universityLists[j] = node->universityLists[j-1];
        }

        strcpy(node->keys[i+1], department_name);
        node->universityLists[i+1] = insertSortedUni(NULL, data);
        node->numKeys++;

    } else {
        while (i >= 0 && cmpDepartments(department_name, node->keys[i]) < 0) i--;
        i++;
        if (node->children[i]->numKeys == ORDER - 1) {
            splitChild(node, i);
            if (cmpDepartments(department_name, node->keys[i]) > 0) i++;
        }
        insertNonFull(node->children[i], department_name, data);
    }
}

void insert(const char* department_name, UniPlacement data) {
    if (!root) {
        root = createNode(1);
        strcpy(root->keys[0], department_name);
        root->universityLists[0] = insertSortedUni(NULL, data);
        root->numKeys = 1;
        return;
    }

    if (root->numKeys == ORDER - 1) {
        Node* newRoot = createNode(0);
        newRoot->children[0] = root;
        splitChild(newRoot, 0);
        root = newRoot;
    }
    insertNonFull(root, department_name, data);
}




void search(const char* department, int rank){
    /*
    for (int i = 0; i < recordSize; i++) {
        if (strcasecmp(UniPlacements[i].department_name, department) == 0) {
            printf("bulunuyor: %s\n", UniPlacements[i].university_name);
        }
    }
    */
    Node* current = root;
    while(current && !current->isLeaf){
        int i = 0;
        while(i<current->numKeys && cmpDepartments(department, current->keys[i]) >=0)
            i++;
        current = current->children[i];
    }
    
    if(!current){
        printf("department not found.\n");
        return;
    }

    for(int i=0;i<current->numKeys;i++){
        //printf("%s\n", current->keys[i]);
        if(strcasecmp(current->keys[i], department) == 0){
            UniNode* node = current->universityLists[i];
            int position = 1;
            //printf("rank %d\n",rank);
            while(node && position < rank){
                //printf("%d\n",position);
                
                node = node->next;
                position++;
            }
            if(node)
                printf("%s with the base placement score %.2lf.\n", node->university_name, node->placement_score);
            else
                printf("university rank not found.\n");
            return;
        }
    }

    printf("department not found.\n");
}

int cmpPlacement(const void* a, const void* b){
    UniPlacement* ua = (UniPlacement*)a;
    UniPlacement* ub = (UniPlacement*)b;

    int cmp = strcasecmp(ua->department_name, ub->department_name);
    if(cmp!=0) return cmp;

    if (ub->placement_score>ua->placement_score) return 1;
    if (ub->placement_score < ua->placement_score) return -1;
    return 0;

}


void bulkLoad(UniPlacement data[], int n) {
    qsort(data, n, sizeof(UniPlacement), cmpPlacement);

    int numLeaves = 0;
    char currentDepartment[100] ="";
    for(int i=0;i<n;i++){
        if(strcmp(currentDepartment, data[i].department_name) !=0){
            strcpy(currentDepartment, data[i].department_name);
            numLeaves++;
        }
    }

    Node** leaves = (Node**)malloc(numLeaves * sizeof(Node*));
    int leafIndex = -1;
    strcpy(currentDepartment, "");

    // Step 1: Create all leaf nodes and link them
    for (int i = 0; i < n; i++) {
        if(strcmp(currentDepartment, data[i].department_name) != 0){
            strcpy(currentDepartment, data[i].department_name);
            leafIndex++;
            leaves[leafIndex] = createNode(1);
            strcpy(leaves[leafIndex]->keys[0], currentDepartment);
            leaves[leafIndex]->numKeys =1;
        }

        leaves[leafIndex] ->universityLists[0] = insertSortedUni(leaves[leafIndex]->universityLists[0], data[i]);

    }

    // Step 2: Build index levels recursively
    for(int i =0; i<numLeaves -1;i++)
        leaves[i]->next = leaves[i+1];
    
    int levelSize = numLeaves;
    Node** currentLevel = leaves;
    while (levelSize > 1) {
        int newLevelSize = (levelSize + ORDER - 2) / (ORDER - 1);
        Node** newLevel = (Node**)malloc(newLevelSize * sizeof(Node*));

        for (int i = 0; i < newLevelSize; i++) {
            newLevel[i] = createNode(0);
            int j;
            for (j = 0; j < ORDER - 1 && (i * (ORDER - 1) + j) < levelSize; j++) {
                newLevel[i]->children[j] = currentLevel[i * (ORDER - 1) + j];
                if (j > 0)
                    strcpy(newLevel[i]->keys[j - 1], currentLevel[i * (ORDER - 1) + j]->keys[0]);
            }
            newLevel[i]->children[j] = currentLevel[i * (ORDER - 1) + j - 1]->next;
            newLevel[i]->numKeys = j - 1;
        }
        free(currentLevel);
        currentLevel = newLevel;
        levelSize = newLevelSize;
    }
    root = currentLevel[0];
    free(currentLevel);
}


void reading_file(){
    //separator türünü belirle
    char sep; 

    //okunacak ve yazılacak dosyalar açıldı
    FILE *fptr;
    fptr = fopen("yok_atlas.csv","r"); 

    //dosya kontrolleri
    if(fptr == NULL)
    {
        puts("error opening file!");
        exit (1);
    }


    //okunacak her record için alan açıldı
    char line[500];

    //ilk satır atlandı
    fgets(line,sizeof(line),fptr);
    line[strcspn(line, "\r\n")] = 0;
    //record için başlangıç değeri verildi.
    recordSize = 0;

    //tüm satırlar yani records döngüde struct yapısına atıldı
    while(fgets(line,sizeof(line),fptr)){
        //her record yani satır pointer olarak tutuldu
        char *ptr = line;

        //her field için belli bir alan açıldı
        char field[50];

        //field sayısı ve field pozisyonu için başlangıç değerleri oluşturuldu
        int field_num = 0;
        int field_location = 0;

        //pointer yani line bitene kadar devam edildi
        int inQuotes = 0;
        while(*ptr !='\0'){
            if(*ptr == '\"'){
                inQuotes =!inQuotes;
            }else if((*ptr == ',' || *ptr == '\n' || *ptr == '\t') && !inQuotes){
                //yeni field geçişi için okunan field sıfırlandı
                field[field_location]='\0';

                field[strcspn(field, "\r\n")] = 0;
                //field numarasına göre field ataması yapıldı
                if(field_num ==0){
                    UniPlacements[recordSize].id = atoi(field);
                }
                else if(field_num == 1){
                    
                    strcpy(UniPlacements[recordSize].university_name,field);
                }
                else if(field_num == 2){
                    
                    strcpy(UniPlacements[recordSize].department_name,field);
                }
                else if(field_num == 3){
                    
                    UniPlacements[recordSize].placement_score = atof(field);
                }

                //field pozisyonu başlangıç değerine geri döndü ve field numarası 1 arttı
                field_location = 0;
                field_num++;
            } else{
                //eğer field null ise pozisyonu arttır ve sonraki field kontrolüne başla
                field[field_location++] = *ptr;
            }
            //sonraki line geç
            ptr++;
        }
        //kkaydedilen record sayısını 1 attır
        recordSize++;
    }
    //dosyaları kapat
    fclose(fptr);


    //csv dosyanın okunduğunu ve binary dosyanın kaydedildiğini print et
    printf("\n %d records read.\n", recordSize);
}

int CalculateHeight(Node* node){
    int height =0 ;
    while(node && !node->isLeaf){
        height++;
        node =node->children[0];
    }
    return height;
}




int main(int argc, char* argv[]) {
    if(argc!= 2){
        printf("usage: %s <1=sequential | 2=bulk>\n", argv[0]);
        return 1;
    }

    reading_file();

    clock_t start, end;
    double time;


    if(atoi(argv[1]) ==1){

        printf("\n--- Sequential Insert ---\n");
        start = clock();
        for(int i =0;i<recordSize;i++)
            insert(UniPlacements[i].department_name, UniPlacements[i]);
        end = clock();
        time = ((double)(end - start)) / CLOCKS_PER_SEC;
        printf("total insert time: %.6f seconds\n", time);
        printf("Memory Usage: %.2f MB\n", (totalNodeMemory + totalUniNodeMemory) / (1024.0 * 1024.0));
        printf("total split count: %d\n", splitCount);
        printf("tree height: %d\n", CalculateHeight(root));
    }else{
        printf("\n--- Bulk Loading ---\n");
        replacementSelectionSort("yok_atlas.csv");
        start = clock();
        bulkLoad(UniPlacements, recordSize);
        end = clock();
        time = ((double)(end - start)) / CLOCKS_PER_SEC;
        printf("bulk loading time: %.6f seconds\n", time);
        printf("Memory Usage: %.2f MB\n", (totalNodeMemory + totalUniNodeMemory) / (1024.0 * 1024.0));
        printf("tree height: %d\n", CalculateHeight(root));
    }

    char department[100];
    int rank;
    printf("\nSearch test: \nEnter department name: ");
    scanf(" %[^\n]%*c", department);
    printf("Enter rank: ");
    scanf("%d", &rank);

    start = clock();
    search(department, rank);
    end = clock();
    time = ((double)(end - start)) / CLOCKS_PER_SEC;
    printf("Search time: %.6f seconds\n", time);
    return 0;
}

