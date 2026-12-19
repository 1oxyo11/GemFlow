#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include <utility>

namespace gem {
inline constexpr int W=8, H=8;
enum class Mode { Moves, Timed, Casual };
enum class GemType : uint8_t { None, Red, Orange, Yellow, Green, Blue, Purple };
enum class SpecialType : uint8_t { None, LineH, LineV, Bomb, Rainbow };
enum class State { Menu, Idle, Presenting, Paused, Replay, Ended };
enum class Outcome { Ongoing, Win, Lose, CasualFinished, Error };
enum class Status { Accepted, Bounced, Rejected };
enum class EventKind { Swap, Bounce, Clear, IceHit, SpawnSpecial, Activate, Drop, Fill, Score, Shuffle };
struct Pos { int x{}, y{}; };
inline constexpr bool inRange(Pos p) { return p.x>=0 && p.x<W && p.y>=0 && p.y<H; }
struct Cell { GemType type{GemType::None}; SpecialType special{SpecialType::None}; uint8_t ice{}; };
using Board=std::array<std::array<Cell,W>,H>;
struct IceDef { Pos pos; uint8_t layers{}; };
struct LevelDef { int id{}, targetScore{}, moves{}, seconds{}; std::vector<IceDef> ice; };
struct Snapshot {
 Board board{}; Mode mode{Mode::Moves}; State state{State::Menu}; Outcome outcome{Outcome::Ongoing};
 int levelId{}, targetScore{}, score{}, movesLeft{}, remainingMs{}, bonus{}, stars{};
 bool canUndo{}, canReplay{};
};
struct CellChange { Pos pos; Cell after; };
struct Motion { Pos from, to; }; // Fill: from.y < 0 for off-board origin
struct Event {
 EventKind kind{}; int round{}; int scoreDelta{};
 std::vector<Pos> affected; std::vector<CellChange> changes; std::vector<Motion> motions;
};
struct ActionResult { Status status{Status::Rejected}; Snapshot before, after; std::vector<Event> events; std::string message; };
struct Result { bool ok{}; std::string message; };
class IGameController {
public:
 virtual ~IGameController()=default;
 virtual Result start(const LevelDef&, Mode, uint32_t seed)=0;
 virtual Snapshot snapshot() const=0;
 virtual ActionResult swap(Pos a, Pos b)=0;
 virtual std::optional<std::pair<Pos,Pos>> hint() const=0;
 virtual ActionResult shuffle()=0;
 virtual ActionResult undo()=0;
 virtual Snapshot tick(int elapsedMs)=0;
 virtual Snapshot finishPresentation()=0;
 virtual Result pause()=0;
 virtual Result resume()=0;
 virtual Result finishCasual()=0;
 virtual Result enterReplay()=0;
 virtual Result leaveReplay()=0;
 virtual std::vector<ActionResult> replay() const=0;
 virtual Result save(const std::string& path) const=0;
 virtual Result load(const std::string& path)=0;
};
} // namespace gem
