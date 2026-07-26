#include<iostream>
#include<fstream>
#include<windows.h>
#include<conio.h>
#include<math.h>
#include<cstdlib>
#include<limits>

using namespace std;


// helper functions

void getRowColbyLeftClick(int& rpos, int& cpos)
{
    HANDLE hInput = GetStdHandle(STD_INPUT_HANDLE);
    DWORD eventsRead;
    INPUT_RECORD inputRecord;

    SetConsoleMode(
        hInput,
        ENABLE_PROCESSED_INPUT | ENABLE_MOUSE_INPUT | ENABLE_EXTENDED_FLAGS
    );

    while (true)
    {
        ReadConsoleInput(hInput, &inputRecord, 1, &eventsRead);

        if (inputRecord.EventType != MOUSE_EVENT) {
            continue;
        }

        const MOUSE_EVENT_RECORD& mouseEvent = inputRecord.Event.MouseEvent;

        if (
            mouseEvent.dwEventFlags == 0 &&
            (mouseEvent.dwButtonState & FROM_LEFT_1ST_BUTTON_PRESSED)
        )
        {
            cpos = mouseEvent.dwMousePosition.X;
            rpos = mouseEvent.dwMousePosition.Y;
            return;
        }
    }
}

void gotoRowCol(int rpos, int cpos)
{
    COORD scrn;
    HANDLE hOuput = GetStdHandle(STD_OUTPUT_HANDLE);
    scrn.X = cpos;
    scrn.Y = rpos;
    SetConsoleCursorPosition(hOuput, scrn);
}

void color(int k)
{
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, k);
}

void hideConsoleCursor()
{
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(hConsole, &cursorInfo);
    cursorInfo.bVisible = false;
    SetConsoleCursorInfo(hConsole, &cursorInfo);
}


int readInteger(const char prompt[])
{
    int value;

    while (true) {
        cout << prompt;

        if (cin >> value) {
            return value;
        }

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Please enter a whole number." << endl;
    }
}



// game structures

struct Cell
{
    bool isMine;
    bool isFlagged;
    int nCount;
    bool isOpen;
    bool isPending;
};


struct Box
{
    int r;
    int c;
    Box* next;
};


// timer functions

void startTimer(unsigned int& startTime)
{
    startTime = GetTickCount();
}


int getElapsedTime(unsigned int startTime, int previousTime)
{
    unsigned int currentTime = GetTickCount();
    return previousTime + (currentTime - startTime) / 1000;
}


void stopTimer(unsigned int startTime, int& previousTime)
{
    previousTime = getElapsedTime(startTime, previousTime);
}



// grid setup

Cell** createGrid(int rows, int cols)
{
    Cell** grid = new Cell * [rows];
    for (int r = 0; r < rows; r++) {
        grid[r] = new Cell[cols];
        for (int c = 0; c < cols; c++) {
            grid[r][c].isMine = false;
            grid[r][c].isFlagged = false;
            grid[r][c].nCount = 0;
            grid[r][c].isOpen = false;
            grid[r][c].isPending = false;
        }
    }

    return grid;
}


void destroyGrid(Cell**& grid, int rows)
{
    if (grid == NULL) {
        return;
    }

    for (int r = 0; r < rows; r++) {
        delete[] grid[r];
    }

    delete[] grid;
    grid = NULL;
}


// cell validity check and mine setup

bool isValidCell(int row, int col, int rows, int cols)
{
    if (row < 0 || row >= rows) {
        return false;
    }

    if (col < 0 || col >= cols) {
        return false;
    }

    return true;
}


void updateNeighborCounts(Cell** grid, int rows, int cols, int mineRow, int mineCol)
{
    for (int r = mineRow - 1; r <= mineRow + 1; r++) {
        for (int c = mineCol - 1; c <= mineCol + 1; c++) {

            if (isValidCell(r, c, rows, cols) == true) {
                if (r != mineRow || c != mineCol) {
                    grid[r][c].nCount++;
                }
            }

        }
    }
}


void placeMines(Cell** grid, int rows, int cols, int mineCount)
{
    int placedMines = 0;

    while (placedMines < mineCount) {

        int row = rand() % rows;
        int col = rand() % cols;

        if (grid[row][col].isMine == false) {
            grid[row][col].isMine = true;
            updateNeighborCounts(grid, rows, cols, row, col);
            placedMines++;

        }
    }
}


// cell opening

bool openCell(Cell** grid, int row, int col, int rows, int cols, int& openedCells, bool& gameOver)
{
    if (isValidCell(row, col, rows, cols) == false) {
        return false;
    }

    if (grid[row][col].isOpen == true) {
        return false;
    }

    if (grid[row][col].isFlagged == true) {
        return false;
    }

    grid[row][col].isOpen = true;

    if (grid[row][col].isMine == true) {
        gameOver = true;
        return true;
    }

    openedCells++;

    return true;
}


void revealAllMines(Cell** grid, int rows, int cols)
{
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (grid[r][c].isMine) {
                grid[r][c].isOpen = true;
            }
        }
    }
}


// pending list for cascade opening

void addPendingCell(Box*& start, Box*& end, Cell** grid, int row, int col, int rows, int cols)
{
    if (isValidCell(row, col, rows, cols) == false) {
        return;
    }
    if (grid[row][col].isOpen == true) {
        return;
    }
    if (grid[row][col].isFlagged == true) {
        return;
    }
    if (grid[row][col].isMine == true) {
        return;
    }
    if (grid[row][col].isPending == true) {
        return;
    }

    Box* newBox = new Box;

    newBox->r = row;
    newBox->c = col;
    newBox->next = NULL;

    if (start == NULL) {
        start = newBox;
        end = newBox;
    }
    else {
        end->next = newBox;
        end = newBox;
    }

    grid[row][col].isPending = true;
}


void cascadeOpenCells(Cell** grid, int row, int col, int rows, int cols, int& openedCells, bool& gameOver)
{
    if (isValidCell(row, col, rows, cols) == false) {
        return;
    }

    if (grid[row][col].isFlagged == true ||
        grid[row][col].isOpen == true ||
        grid[row][col].isMine == true) {
        return;
    }

    Box* start = NULL;
    Box* end = NULL;

    addPendingCell(start, end, grid, row, col, rows, cols);

    while (start != NULL) {

        Box* current = start;
        start = start->next;

        if (start == NULL) {
            end = NULL;
        }

        int currentRow = current->r;
        int currentCol = current->c;

        delete current;

        grid[currentRow][currentCol].isPending = false;

        openCell(grid, currentRow, currentCol, rows, cols, openedCells, gameOver);

        if (grid[currentRow][currentCol].nCount == 0) {

            for (int r = currentRow - 1; r <= currentRow + 1; r++) {
                for (int c = currentCol - 1; c <= currentCol + 1; c++) {

                    if (r != currentRow || c != currentCol) {
                        addPendingCell(start, end, grid, r, c, rows, cols);
                    }

                }
            }
        }
    }
}


// win and flag functions

bool checkWinCondition(int openedCells, int rows, int cols, int mineCount)
{
    int safeCells = (rows * cols) - mineCount;

    if (openedCells == safeCells) {
        return true;
    }

    return false;
}


bool toggleFlag(Cell** grid, int row, int col, int rows, int cols, int& flaggedCells)
{
    if (isValidCell(row, col, rows, cols) == false) {
        return false;
    }

    if (grid[row][col].isOpen == true) {
        return false;
    }

    if (grid[row][col].isFlagged == true) {

        grid[row][col].isFlagged = false;
        flaggedCells--;
    }
    else {

        grid[row][col].isFlagged = true;
        flaggedCells++;
    }

    return true;
}


// display grid

void displayGrid(Cell** grid, int rows, int cols, int mineCount, int openedCells, int flaggedCells,
    bool flagMode, bool gameOver, bool gameWon, int elapsedTime, int messageCode)
{
    system("cls");
    color(15);

    gotoRowCol(0, 0);
    cout << "MINESWEEPER";

    gotoRowCol(1, 0);
    cout << "Actions:";

    gotoRowCol(1, 10);
    if (flagMode == false) {
        color(10);
    }
    else {
        color(7);
    }
    cout << "[OPEN]";

    gotoRowCol(1, 20);
    if (flagMode == true) {
        color(14);
    }
    else {
        color(7);
    }
    cout << "[FLAG]";

    color(11);

    gotoRowCol(1, 30);
    cout << "[SAVE]";

    gotoRowCol(1, 40);
    cout << "[LOAD]";

    color(12);

    gotoRowCol(1, 50);
    cout << "[QUIT]";

    color(15);

    gotoRowCol(2, 0);
    cout << "Mode: ";

    if (flagMode == true) {
        color(14);
        cout << "FLAG";
    }
    else {
        color(10);
        cout << "OPEN";
    }

    color(15);

    cout << "     Mines: " << mineCount;
    cout << "     Flags: " << flaggedCells << "/" << mineCount;
    cout << "     Opened: " << openedCells;
    cout << "     Time: " << elapsedTime << " seconds";

    gotoRowCol(3, 0);
    cout << "Select OPEN or FLAG, then left-click a cell.";

    gotoRowCol(4, 0);

    if (gameOver == true) {
        if (gameWon == true) {
            color(10);
            cout << "You won. Click LOAD or QUIT.";
        }
        else {
            color(12);
            cout << "Game over. Click LOAD or QUIT.";
        }
    }
    else {
        color(15);

        if (messageCode == 1) {
            cout << "Game saved successfully.";
        }
        else if (messageCode == 2) {
            cout << "Game could not be saved.";
        }
        else if (messageCode == 3) {
            cout << "Game loaded successfully.";
        }
        else if (messageCode == 4) {
            cout << "No saved game was found.";
        }
    }

    for (int r = 0; r < rows; r++) {
        gotoRowCol(7 + r, 4);

        for (int c = 0; c < cols; c++) {
            if (grid[r][c].isOpen == false) {
                if (grid[r][c].isFlagged == true) {
                    color(14);
                    cout << "[F] ";
                }
                else {
                    color(8);
                    cout << "[#] ";
                }
            }
            else if (grid[r][c].isMine == true) {
                color(12);
                cout << "[*] ";
            }
            else if (grid[r][c].nCount == 0) {
                color(7);
                cout << "[.] ";
            }
            else {
                color(15);
                cout << "[" << grid[r][c].nCount << "] ";
            }
        }
    }

    color(15);
    gotoRowCol(7 + rows + 2, 0);
}


// save game

bool saveGame(Cell** grid, int rows, int cols, int mineCount, int openedCells, int flaggedCells,
    bool gameOver, bool gameWon, int elapsedTime)
{
    ofstream fout("savegame.dat", ios::binary);

    if (!fout) {
        return false;
    }

    fout.write((char*)&rows, sizeof(rows));
    fout.write((char*)&cols, sizeof(cols));
    fout.write((char*)&mineCount, sizeof(mineCount));
    fout.write((char*)&openedCells, sizeof(openedCells));
    fout.write((char*)&flaggedCells, sizeof(flaggedCells));
    fout.write((char*)&gameOver, sizeof(gameOver));
    fout.write((char*)&gameWon, sizeof(gameWon));
    fout.write((char*)&elapsedTime, sizeof(elapsedTime));

    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            fout.write((char*)&grid[r][c].isMine, sizeof(grid[r][c].isMine));
            fout.write((char*)&grid[r][c].isFlagged, sizeof(grid[r][c].isFlagged));
            fout.write((char*)&grid[r][c].nCount, sizeof(grid[r][c].nCount));
            fout.write((char*)&grid[r][c].isOpen, sizeof(grid[r][c].isOpen));
        }
    }

    if (!fout) {
        fout.close();
        return false;
    }

    fout.close();
    return true;
}


// load game

bool loadGame(Cell**& grid, int& rows, int& cols,int& mineCount, int& openedCells, int& flaggedCells,
    bool& gameOver, bool& gameWon, int& elapsedTime)
{
    ifstream fin("savegame.dat", ios::binary);

    if (!fin) {
        return false;
    }

    int loadedRows;
    int loadedCols;
    int loadedMines;
    int loadedOpened;
    int loadedFlags;
    int loadedTime;

    bool loadedGameOver;
    bool loadedGameWon;

    fin.read((char*)&loadedRows, sizeof(loadedRows));
    fin.read((char*)&loadedCols, sizeof(loadedCols));
    fin.read((char*)&loadedMines, sizeof(loadedMines));
    fin.read((char*)&loadedOpened, sizeof(loadedOpened));
    fin.read((char*)&loadedFlags, sizeof(loadedFlags));
    fin.read((char*)&loadedGameOver, sizeof(loadedGameOver));
    fin.read((char*)&loadedGameWon, sizeof(loadedGameWon));
    fin.read((char*)&loadedTime, sizeof(loadedTime));

    if (!fin) {
        fin.close();
        return false;
    }

    if (loadedRows <= 0 || loadedCols <= 0 || loadedMines <= 0 || loadedMines >= loadedRows * loadedCols)
    {
        fin.close();
        return false;
    }

    Cell** tempGrid = createGrid(loadedRows, loadedCols);

    for (int r = 0; r < loadedRows; r++) {
        for (int c = 0; c < loadedCols; c++) {

            fin.read((char*)&tempGrid[r][c].isMine, sizeof(tempGrid[r][c].isMine));
            fin.read((char*)&tempGrid[r][c].isFlagged, sizeof(tempGrid[r][c].isFlagged));
            fin.read((char*)&tempGrid[r][c].nCount, sizeof(tempGrid[r][c].nCount));
            fin.read((char*)&tempGrid[r][c].isOpen, sizeof(tempGrid[r][c].isOpen));

            tempGrid[r][c].isPending = false;
        }
    }

    if (!fin) {
        fin.close();
        destroyGrid(tempGrid, loadedRows);
        return false;
    }

    fin.close();

    destroyGrid(grid, rows);

    grid = tempGrid;
    rows = loadedRows;
    cols = loadedCols;
    mineCount = loadedMines;
    openedCells = loadedOpened;
    flaggedCells = loadedFlags;
    gameOver = loadedGameOver;
    gameWon = loadedGameWon;
    elapsedTime = loadedTime;

    return true;
}

// convert mouse position to grid cell

bool getClickedCell(int mouseRow, int mouseCol, int rows, int cols, int& selectedRow, int& selectedCol)
{
    if (mouseRow < 7 || mouseRow >= 7 + rows) {
        return false;
    }

    if (mouseCol < 4) {
        return false;
    }

    int relativeCol = mouseCol - 4;

    selectedRow = mouseRow - 7;
    selectedCol = relativeCol / 4;

    if (selectedCol >= cols) {
        return false;
    }

    if (relativeCol % 4 == 3) {
        return false;
    }

    return true;
}


// main game loop

void runGameLoop(Cell**& grid, int& rows, int& cols, int& mineCount, int& openedCells, int& flaggedCells,
    bool& gameOver, bool& gameWon, unsigned int& startTime, int& elapsedTime)
{
    bool flagMode = false;
    bool quitGame = false;

    int messageCode = 0;

    while (quitGame == false) {

        int displayedTime;

        if (gameOver == true) {
            displayedTime = elapsedTime;
        }
        else {
            displayedTime = getElapsedTime(startTime, elapsedTime);
        }

        displayGrid(grid, rows, cols, mineCount, openedCells, flaggedCells, flagMode, gameOver, gameWon, displayedTime, messageCode);

        messageCode = 0;

        int mouseRow;
        int mouseCol;

        getRowColbyLeftClick(mouseRow, mouseCol);

        if (mouseRow == 1 && mouseCol >= 10 && mouseCol < 16)
        {
            flagMode = false;
            continue;
        }

        if (mouseRow == 1 && mouseCol >= 20 && mouseCol < 26)
        {
            flagMode = true;
            continue;
        }

        if (mouseRow == 1 && mouseCol >= 30 && mouseCol < 36)
        {
            int timeToSave;
            if (gameOver == true) {
                timeToSave = elapsedTime;
            }
            else {
                timeToSave =
                    getElapsedTime(startTime, elapsedTime);
            }

            if (saveGame(grid, rows, cols, mineCount, openedCells, flaggedCells,
                gameOver, gameWon, timeToSave) == true)
            {
                messageCode = 1;
            }
            else {
                messageCode = 2;
            }

            continue;
        }

        if (mouseRow == 1 && mouseCol >= 40 && mouseCol < 46)
        {
            if (loadGame(grid, rows, cols, mineCount, openedCells, flaggedCells, gameOver,
                gameWon, elapsedTime) == true)
            {
                if (gameOver == false) {
                    startTimer(startTime);
                }

                flagMode = false;
                messageCode = 3;
            }
            else {
                messageCode = 4;
            }

            continue;
        }

        if (mouseRow == 1 && mouseCol >= 50 && mouseCol < 56)
        {
            quitGame = true;
            continue;
        }

        int selectedRow;
        int selectedCol;

        if (getClickedCell(mouseRow, mouseCol, rows, cols, selectedRow, selectedCol) == false)
        {
            continue;
        }

        if (gameOver == true) {
            continue;
        }

        if (flagMode == true) {

            toggleFlag(grid, selectedRow, selectedCol, rows, cols, flaggedCells);
        }
        else {

            if (grid[selectedRow][selectedCol].isFlagged == true || grid[selectedRow][selectedCol].isOpen == true)
            {
                continue;
            }

            if (grid[selectedRow][selectedCol].isMine == false && grid[selectedRow][selectedCol].nCount == 0)
            {
                cascadeOpenCells(grid, selectedRow, selectedCol, rows, cols, openedCells, gameOver);
            }
            else {
                openCell(grid, selectedRow, selectedCol, rows, cols, openedCells, gameOver);
            }

            if (gameOver == true) {
                gameWon = false;
                revealAllMines(grid, rows, cols);
                stopTimer(startTime, elapsedTime);
            }
            else if (checkWinCondition(openedCells, rows, cols, mineCount) == true)
            {
                gameOver = true;
                gameWon = true;

                stopTimer(startTime, elapsedTime);
            }
        }
    }
}


// main function

int main()
{
    hideConsoleCursor();
    color(15);

    Cell** grid = NULL;

    int rows = 0;
    int cols = 0;
    int mineCount = 0;
    int openedCells = 0;
    int flaggedCells = 0;
    int elapsedTime = 0;

    unsigned int startTime = 0;

    bool gameOver = false;
    bool gameWon = false;

    cout << "Minesweeper Console Game" << endl;
    cout << "1. New Game" << endl;
    cout << "2. Load Game" << endl;
    int choice = readInteger("Enter choice: ");

    while (choice != 1 && choice != 2) {
        cout << "Invalid choice." << endl;
        choice = readInteger("Enter 1 or 2: ");
    }

    if (choice == 2) {

        if (loadGame(grid, rows, cols, mineCount, openedCells, flaggedCells, gameOver,
            gameWon, elapsedTime) == true){
            if (gameOver == false) {
                startTimer(startTime);
            }
        }
        else {
            cout << "No saved game found. Starting new game."
                << endl;

            choice = 1;
        }
    }

    if (choice == 1) {

        while (true)
        {
            rows = readInteger("Enter rows (5-20): ");
            cols = readInteger("Enter columns (5-30): ");
            mineCount = readInteger("Enter mines: ");

            if (
                rows >= 5 && rows <= 20 &&
                cols >= 5 && cols <= 30 &&
                mineCount > 0 &&
                mineCount < rows * cols
            ) {
                break;
            }

            cout << "Invalid values. Enter again." << endl;
        }

        grid = createGrid(rows, cols);

        srand(GetTickCount());

        placeMines(grid, rows, cols, mineCount);

        openedCells = 0;
        flaggedCells = 0;
        elapsedTime = 0;

        gameOver = false;
        gameWon = false;

        startTimer(startTime);
    }

    if (grid != NULL) {
        runGameLoop(grid, rows, cols, mineCount, openedCells, flaggedCells, gameOver,
            gameWon, startTime, elapsedTime);
    }

    destroyGrid(grid, rows);

    color(15);
    gotoRowCol(7 + rows + 4, 0);
    cout << "Game closed." << endl;

    return 0;
}