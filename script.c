#include <stdio.h>
#include <stdlib.h> // rand(), srand()
#include <string.h> // strcmp(), strncmp()
#include <time.h> // time()

void newGame(); // newGame() is called in playGame(), but playGame() is declared before newGame()

// Available sizes for 5 ships
int shipSizes[5] = {4, 3, 3, 2, 2};

typedef struct {
	int id;
	char name[50];
	char playerBoard[8][8];
	char computerBoard[8][8];
	char playerView[8][8]; // How player sees computer board
	int playerTurn; // 1 - player, 0 - computer
	int playerShots;
	int playerHits;
	int computerShots;
	int computerHits;
} SaveGame;



// Fill board with empty cells
void initializeBoard(char board[8][8]) {
	for (int i = 0; i < 8; i++)
		for (int j = 0; j < 8; j++)
			board[i][j] = '.';
}



// Print board
void printBoard(char board[8][8]) {
	printf("  ");
	for (int i = 0; i < 8; i++)
		printf(" %d ", i + 1);
	printf("\n");

	for (int i = 0; i < 8; i++) {
		printf("%c ", 'a' + i); // For example, 'a' + 1 is 'b', because 'a' in ASCII is 97 and 'b' is 98

		for (int j = 0; j < 8; j++) {
			printf(" %c ", board[i][j]);
		}

		printf("\n");
	}
}



// Check if we can place ship 
int canPlace(char board[8][8], int r, int c, int size, int dir) {
	for (int i = 0; i < size; i++) {
		int rr = r + (dir ? i : 0); // dir = 1 --> vertical ship
		int cc = c + (!dir ? i : 0); // dir = 0 --> horizontal ship


		if (rr < 0 || rr >= 8 || cc < 0 || cc >= 8)
			return 0;

		// Check surrounding cells
		for (int dr = -1; dr <= 1; dr++) {
			for (int dc = -1; dc <= 1; dc++) {
				int nr = rr + dr;
				int nc = cc + dc;

			/*  rr-1,cc-1   rr-1,cc   rr-1,cc+1
				
				rr,  cc-1   rr,  cc   rr,  cc+1
				
				rr+1,cc-1   rr+1,cc   rr+1,cc+1  */ 

				if (nr >= 0 && nr < 8 && nc >= 0 && nc < 8) {
					if (board[nr][nc] == 'S')
						return 0;
				}
			}
		}
	}

	return 1;
}



// Add ships to board
void addShips(char board[8][8]) {
	for (int s = 0; s < 5; s++) {
		int size = shipSizes[s];
		int placed = 0;

		while (!placed) {
			int r = rand() % 8;
			int c = rand() % 8;
			int dir = rand() % 2;

			if (canPlace(board, r, c, size, dir)) {
				for (int i = 0; i < size; i++) {
					int rr = r + (dir ? i : 0);
					int cc = c + (!dir ? i : 0);
					board[rr][cc] = 'S';
				}
				placed = 1;
			}
		}
	}
}



// Count remaining ships (actually remaining ship cells)
int remainingShips(char board[8][8]) {
	int count = 0;

	for (int i = 0; i < 8; i++)
		for (int j = 0; j < 8; j++)
			if (board[i][j] == 'S')
				count++;

	return count;
}



// Player turn
void playerTurnFunc(SaveGame *g) {
	int r, c;
	char rChar;

	printf("Enter shot (\"a1\" or \"a 1\" ): ");
	if (scanf(" %c %d", &rChar, &c) != 2) {
		printf("\nInvalid input, skip your move\n");
		while (getchar() != '\n'); // Clear broken input line, so the game won't automatically continue on the next move
		return; 
	}

	r = rChar - 'a';
	c = c - 1;

	if (r < 0 || r >= 8 || c < 0 || c >= 8) {
		printf("\nOut of bounds, skip your move\n");
		while (getchar() != '\n');
		return;
	}

	if (g->playerView[r][c] != '.') {
		printf("\nAlready targeted\n");
		return;
	}

	if (g->computerBoard[r][c] == 'S') {
		printf("\nHit\n");
		g->playerView[r][c] = 'X';
		g->computerBoard[r][c] = 'X';
		g->playerHits++;
	} else {
		printf("\nMiss\n");
		g->playerView[r][c] = 'O';
	}	
	g->playerShots++;
}



// Create list of available moves for the computer
typedef struct {
	int r;
	int c;
} Cell;

Cell availableMoves[64];
int moveCount = 0;

void initMoves() {
	moveCount = 0;

	for (int r = 0; r < 8; r++) {
		for (int c = 0; c < 8; c++) {
			availableMoves[moveCount].r = r;
			availableMoves[moveCount].c = c;
			moveCount++;
		}
	}
}

// Computer turn
void computerTurnFunc(SaveGame *g) {
	int idx = rand() % moveCount;

	int r = availableMoves[idx].r;
	int c = availableMoves[idx].c;

	// Remove chosen move by swapping with the last and removing the last (moveCount--)
	availableMoves[idx] = availableMoves[moveCount - 1];
	moveCount--;

	printf("\nComputer shoots: %c %d\n", 'a' + r, c + 1);

	if (g->playerBoard[r][c] == 'S') {
		printf("Hit\n");
		g->playerBoard[r][c] = 'X';
		g->computerHits++;
	} else {
		printf("Miss\n");
		g->playerBoard[r][c] = 'O';
	}
	g->computerShots++;
}



// Get next ID (based on file count)
int getNextID() {
	FILE *f = fopen("saves.txt", "r");
	if (!f) return 0;

	char line[256];
	int count = 0;

	while (fgets(line, sizeof(line), f)) {
		if (strncmp(line, "ID:", 3) == 0)
			count++;
	}

	fclose(f);
	return count;
}



// Save full game state to TXT
void saveGame(SaveGame *g) {
	FILE *f = fopen("saves.txt", "a");
	if (!f) return;

	fprintf(f, "ID: %d\n", g->id);
	fprintf(f, "NAME: %s\n", g->name);
	fprintf(f, "TURN: %d\n", g->playerTurn);
	fprintf(f, "STATS: %d %d %d %d\n", g->playerShots, g->playerHits, g->computerShots, g->computerHits);

	// Player board
	fprintf(f, "PLAYER\n");
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++)
			fprintf(f, "%c ", g->playerBoard[i][j]);
		fprintf(f, "\n");
	}

	// Computer board
	fprintf(f, "COMPUTER\n");
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++)
			fprintf(f, "%c ", g->computerBoard[i][j]);
		fprintf(f, "\n");
	}

	// View board
	fprintf(f, "VIEW\n");
	for (int i = 0; i < 8; i++) {
		for (int j = 0; j < 8; j++)
			fprintf(f, "%c ", g->playerView[i][j]);
		fprintf(f, "\n");
	}

	fprintf(f, "END\n\n");

	fclose(f);

	printf("Game saved\n");
}



// List all saved games
void listAllGames() {
	FILE *f = fopen("saves.txt", "r");
	if (!f) {
		printf("\nNo saves found.\n");
		return;
	}

	char line[256];

	while (fgets(line, sizeof(line), f)) {
		if (strncmp(line, "ID:", 3) == 0)
			printf("\n%s", line);

		if (strncmp(line, "NAME:", 5) == 0)
			printf("%s", line);
        
	}

	fclose(f);
}



// List saves by player name
void listByName() {
	FILE *f = fopen("saves.txt", "r");
	if (!f) {
		printf("\nNo saves found.\n");
		return;
	}

	char line[256];
	char name[50];
	int id;
	int foundBlock = 0;
	char search[50];

	printf("Enter name: ");
	scanf("%s", search);

	while (fgets(line, sizeof(line), f)) {

		if (strncmp(line, "ID:", 3) == 0) {
			sscanf(line, "ID: %d", &id);
			foundBlock = 1;
		}

		if (strncmp(line, "NAME:", 5) == 0 && foundBlock) {
			sscanf(line, "NAME: %s", name);

			if (strcmp(name, search) == 0) {
				printf("ID %d\n%s\n", id, name);
			}

			foundBlock = 0; 
		}
	}

	fclose(f);
}



// Show board from save
void showBoardFromSave() {
	FILE *f = fopen("saves.txt", "r");
	if (!f) return;

	int id;
	printf("Enter ID: ");
	scanf("%d", &id);

	char line[256];
	int currentID = -1;

	while (fgets(line, sizeof(line), f)) {

		if (strncmp(line, "ID:", 3) == 0) {
			sscanf(line, "ID: %d", &currentID);
		}

		if (currentID == id && strncmp(line, "PLAYER", 6) == 0) {
			printf("\nBoard found for ID %d:\n", id);
			while (fgets(line, sizeof(line), f)) {
				if (strncmp(line, "COMPUTER", 8) == 0)
					break;
				printf("%s", line);
			}
			break;
		}
	}

	fclose(f);
}



// Load full game state
int loadGame(SaveGame *g) {
	FILE *f = fopen("saves.txt", "r");
	if (!f) return 0;

	initMoves();

	int id;
	printf("Enter ID: ");
	scanf("%d", &id);

	char line[256];
	int currentID = -1;
	int found = 0;

	while (fgets(line, sizeof(line), f)) {

		if (strncmp(line, "ID:", 3) == 0) {
			sscanf(line, "ID: %d", &currentID);
		}

		if (currentID == id) {
			found = 1;

			sscanf(fgets(line, 256, f), "NAME: %s", g->name);
			sscanf(fgets(line, 256, f), "TURN: %d", &g->playerTurn);
			sscanf(fgets(line, 256, f), "STATS: %d %d %d %d", &g->playerShots, &g->playerHits, &g->computerShots, &g->computerHits);
			

			// Player board
			fgets(line, 256, f);
			for (int i = 0; i < 8; i++)
				for (int j = 0; j < 8; j++)
					fscanf(f, " %c", &g->playerBoard[i][j]);

			// Computer board
			fgets(line, 256, f);
			fgets(line, 256, f);
			for (int i = 0; i < 8; i++)
				for (int j = 0; j < 8; j++)
					fscanf(f, " %c", &g->computerBoard[i][j]);

			// View board
			fgets(line, 256, f);
			fgets(line, 256, f);
			for (int i = 0; i < 8; i++)
				for (int j = 0; j < 8; j++)
					fscanf(f, " %c", &g->playerView[i][j]);

			fclose(f);
			return 1;
		}
	}

	fclose(f);
	return 0;
}



// Game loop
void playGame(SaveGame *g) {
	while (1) {

		printf("\nYOUR BOARD:\n");
		printBoard(g->playerBoard);

		printf("\nENEMY VIEW:\n");
		printBoard(g->playerView);

		if (g->playerTurn)
			playerTurnFunc(g);
		else
			computerTurnFunc(g);
		
		printf("\nPlayer: shots = %d hits = %d\n", g->playerShots, g->playerHits);
		printf("Computer: shots = %d hits = %d\n", g->computerShots, g->computerHits);

		g->playerTurn = !g->playerTurn;

		if (remainingShips(g->computerBoard) == 0) {
			printf("\nYou win!\n");
			break;
		}

		if (remainingShips(g->playerBoard) == 0) {
			printf("\nComputer wins!\n");
			break;
		}

		if (g->playerTurn) {
			int choice;
			printf("\n1) Continue  2) Save & exit\n");
			scanf("%d", &choice);

			if (choice == 2) {
				saveGame(g);
				break;
			}
		}
		
	}
	printf("\n1) New game\n2) Main menu\n");

	int choice;
	scanf("%d", &choice);

	if (choice == 1) {
		newGame();
	}
}



// New game
void newGame() {
	SaveGame g;

	g.id = getNextID();

	initMoves();

	printf("Enter your name: ");
	scanf("%s", g.name);

	initializeBoard(g.playerBoard);
	initializeBoard(g.computerBoard);
	initializeBoard(g.playerView); // C converts the passed 2D array into a pointer to its first row

	addShips(g.playerBoard);
	addShips(g.computerBoard);

	g.playerTurn = 1;

	g.playerShots = 0;
	g.playerHits = 0;
	g.computerShots = 0;
	g.computerHits = 0;

	playGame(&g);
}



// Load menu
void loadMenu() {
	int choice;

	while (1) {
		printf("\n1) List all saved games\n2) List all for a particular player\n3) Show board\n4) Load game\n5) Return to main menu\n");
		scanf("%d", &choice);

		if (choice == 1) listAllGames();
		else if (choice == 2) listByName();
		else if (choice == 3) showBoardFromSave();
		else if (choice == 4) {
			SaveGame g;

			if (loadGame(&g))
				playGame(&g);
			else
				printf("\nNot found.\n");
		}
		else if (choice == 5) break;
	}
}



// Main
int main() {
	srand(time(NULL)); // Starts the random number generator using the current time as the seed

	int choice;

	while (1) {
		printf("\n1) Play new game\n2) Load saved game\n3) Exit game\n");
		scanf("%d", &choice);

		if (choice == 1) newGame();
		else if (choice == 2) loadMenu();
		else if (choice == 3) break;
	}

	return 0;
}