import subprocess
from sys import argv
from pathlib import Path
import time

class Gameboard:
    def __init__(self) -> None:
        self.WHITE_PAWN: str = 'O'
        self.BLACK_PAWN: str = '@'
        self.EMPTY: str = '.'
        self.width: int = 8
        self.height: int = 8

    def board_from_string(self, board_str: str) -> list[list[str]]:
        board: list[list[str]] = []
        for i in range(self.height):
            board.append(list(board_str[i*self.height : (i+1)*self.height]))
        return board

    def board_to_string(self, board: list[list[str]]) -> str:
        return "".join("".join(row) for row in board)

    def apply_move(self, board: list[list[str]], move: str, is_white: bool) -> bool:
        if '-' not in move:
            return False
        
        try:
            parts: list[str] = move.split('-')
            if len(parts) != 2:
                return False
            
            from_pos: str = parts[0].strip()
            to_pos: str = parts[1].strip()
            
            from_col: int = ord(from_pos[0].upper()) - ord('A')
            from_row: int = self.height - int(from_pos[1])
            
            to_col: int = ord(to_pos[0].upper()) - ord('A')
            to_row: int = self.height - int(to_pos[1])
            
            if not (0 <= from_col < self.width and 0 <= from_row < self.height and 0 <= to_col < self.width and 0 <= to_row < self.height):
                return False
            
            piece: str = board[from_row][from_col]
            if is_white and piece != self.WHITE_PAWN:
                return False
            if not is_white and piece != self.BLACK_PAWN:
                return False
            
            board[from_row][from_col] = self.EMPTY
            board[to_row][to_col] = piece
            
            return True
        except (ValueError, IndexError): # oob or incorrect format
            return False

    def check_win(self, board: list[list[str]], is_white: bool) -> bool:
        if is_white:
            # highest rank
            if self.WHITE_PAWN in board[0]:
                return True
            if not any(self.BLACK_PAWN in row for row in board):
                return True
        else:
            # rank 1
            if self.BLACK_PAWN in board[7]:
                return True
            if not any(self.WHITE_PAWN in row for row in board):
                return True
        
        return False

    def play_game(self, binary1_path: str, binary2_path: str, verbose: bool = True) -> dict:
        if not Path(binary1_path).exists():
            raise FileNotFoundError(f"White binary not found: {binary1_path}")
        if not Path(binary2_path).exists():
            raise FileNotFoundError(f"Black binary not found: {binary2_path}")
        
        blackside: str = self.BLACK_PAWN*self.width*2
        buffer: str = self.EMPTY*32
        whiteside: str = self.WHITE_PAWN*self.width*2

        board_str: str = blackside + buffer + whiteside
        board: list[list[str]] = self.board_from_string(board_str)
        
        is_white: bool = True
        move_count: int = 0
        moves_played: list[tuple[str, str]] = []
        white_times: list[float] = []
        black_times: list[float] = []
        
        if verbose:
            print("Game started.")
            print(f"White: {binary1_path}")
            print(f"Black: {binary2_path}")
            print()

        max_moves: int = 500
        
        while move_count < max_moves:
            player_name: str = "White" if is_white else "Black"
            binary_path: str = binary1_path if is_white else binary2_path
            player_char: str = self.WHITE_PAWN if is_white else self.BLACK_PAWN
            
            board_str = self.board_to_string(board)
            
            move: str | None = None
            elapsed_time: float = 0.0
            try:
                start_time: float = time.perf_counter()
                result: subprocess.CompletedProcess = subprocess.run(
                    [binary_path, board_str, player_char],
                    capture_output=True,
                    text=True,
                    timeout=1.0
                )
                end_time: float = time.perf_counter()
                elapsed_time: float = end_time - start_time
                move = result.stdout.strip()
            except subprocess.TimeoutExpired:
                elapsed_time = 1.0 # timeout
                if verbose:
                    print(f"[Move {move_count + 1}] {player_name}: TIMEOUT (passing turn) - {elapsed_time:.4f}s")
                if is_white:
                    white_times.append(elapsed_time)
                else:
                    black_times.append(elapsed_time)
                is_white = not is_white
                continue
            except Exception as e:
                if verbose:
                    print(f"[Move {move_count + 1}] {player_name}: ERROR - {e}")
                return {
                    "winner": "draw",
                    "winning_move": None,
                    "move_count": move_count,
                    "board": board_str,
                    "moves": moves_played,
                    "error": str(e),
                    "white_times": white_times,
                    "black_times": black_times
                }
            
            if is_white:
                white_times.append(elapsed_time)
            else:
                black_times.append(elapsed_time)
            
            if move == "resign":
                winner = "Black" if is_white else "White"
                if verbose:
                    print(f"[Move {move_count + 1}] {player_name}: RESIGN - {elapsed_time:.4f}s")
                    print()
                    print(f"{winner.upper()} WINS by resignation!")
                return {
                    "winner": winner,
                    "winning_move": "resign",
                    "move_count": move_count,
                    "board": board_str,
                    "moves": moves_played,
                    "white_times": white_times,
                    "black_times": black_times
                }
            
            if move is not None and not self.apply_move(board, move, is_white):
                if verbose:
                    print(f"[Move {move_count + 1}] {player_name}: INVALID MOVE \"{move}\" - {elapsed_time:.4f}s")
                winner: str = "Black" if is_white else "White"
                return {
                    "winner": winner,
                    "winning_move": None,
                    "move_count": move_count,
                    "board": self.board_to_string(board),
                    "moves": moves_played,
                    "error": f"Invalid move: {move}",
                    "white_times": white_times,
                    "black_times": black_times
                }
            
            move_count += 1
            if move is not None:
                moves_played.append((player_name.lower(), move))
            
            if verbose:
                print(f"[Move {move_count}] {player_name}: {move} - {elapsed_time:.4f}s")
                self.print_board(self.board_to_string(board))
            
            if self.check_win(board, is_white):
                winner = "White" if is_white else "Black"
                if verbose:
                    print()
                    print(f"{winner.upper()} WINS!")
                return {
                    "winner": winner,
                    "winning_move": move,
                    "move_count": move_count,
                    "board": self.board_to_string(board),
                    "moves": moves_played,
                    "white_times": white_times,
                    "black_times": black_times
                }
            
            is_white = not is_white
        
        if verbose:
            print()
            print(f"DRAW (max moves reached)")
        return {
            "winner": "draw",
            "winning_move": None,
            "move_count": move_count,
            "board": self.board_to_string(board),
            "moves": moves_played,
            "white_times": white_times,
            "black_times": black_times
        }

    def print_board(self, board_str: str) -> None:
        print("  A B C D E F G H")
        for i in range(self.height):
            row: str = board_str[i*self.height:(i+1)*self.height]
            print(f"{self.width-i} {' '.join(row)} {self.width-i}")
        print("  A B C D E F G H")

def separator() -> None:
    print("-" * seplen)

if __name__ == "__main__":
    if len(argv) >= 3:
        white_binary: str = argv[1]
        black_binary: str = argv[2]
    else:
        white: str = "" # name of white player executable
        black: str = "" # name of black player executable
        prefixpath: str = "" # path to the folder where both executables are
        ext: str = "" # set this to "" on Unix systems, ".exe" on Windows. can be any file you can run with "./"
        
        white_binary: str = prefixpath + white + ext
        black_binary: str = prefixpath + black + ext
    
    game: Gameboard = Gameboard()
    verbose: bool = True
    result: dict = game.play_game(white_binary, black_binary, verbose)

    seplen: int = 50

    print()
    separator()
    print("GAME SUMMARY")
    separator()
    print(f"Winner: {result["winner"].upper()}")
    print(f"Moves: {result["move_count"]}")
    
    print()
    print("Timing Statistics:")
    white_times: list[float] = result.get("white_times", [])
    black_times: list[float] = result.get("black_times", [])
    
    white_total: float = sum(white_times)
    white_avg: float = white_total / len(white_times)
    print(f"  White - Total: {white_total:.4f}s | Avg: {white_avg:.4f}s")

    black_total: float = sum(black_times)
    black_avg: float = black_total / len(black_times)
    print(f"  Black - Total: {black_total:.4f}s | Avg: {black_avg:.4f}s | Moves: {len(black_times)}")
    
    print()
    print("Final Board:")
    game.print_board(result["board"])
