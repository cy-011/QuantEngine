import subprocess
import unittest
from pathlib import Path
import csv
import tempfile
import sys


PROJECT_ROOT = Path(__file__).resolve().parents[1]
ENGINE = PROJECT_ROOT / "quantengine"


class TestReplayCli(unittest.TestCase):
    def run_replay(self, filename):
        return subprocess.run(
            [str(ENGINE), "--replay", filename],
            cwd=PROJECT_ROOT,
            input="",
            capture_output=True,
            text=True,
            timeout=10,
        )

    def test_valid_file_executes(self):
        result = self.run_replay("tests/input/replay_valid.csv")

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")

        self.assertIn("Event 1 accepted | Order ID: 1", result.stdout)
        self.assertIn("Event 2 accepted | Order ID: 2", result.stdout)

        self.assertIn(
            "Trade: incoming ID 2 with existing ID 1"
            " | Price: $10.00 | Quantity: 2",
            result.stdout,
        )

        self.assertIn("Processed events: 2\n", result.stdout)
        self.assertIn("Accepted events: 2\n", result.stdout)
        self.assertIn("Rejected events: 0\n", result.stdout)
        self.assertIn("Recorded trades: 1\n", result.stdout)
        self.assertIn("Trade capacity stops: 0\n", result.stdout)

    def test_invalid_file_executes_nothing(self):
        result = self.run_replay(
            "tests/input/replay_invalid_later.csv"
        )

        self.assertEqual(result.returncode, 1)
        self.assertIn("Replay failed: Line 3:", result.stderr)
        self.assertIn("Quantity", result.stderr)

        # Validation must finish before any event executes.
        self.assertEqual(result.stdout, "")

    def test_order_capacity_returns_exit_code_two(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "capacity.csv"

            with open(
                path, "w", newline="", encoding="utf-8"
            ) as csv_file:
                writer = csv.writer(csv_file)
                writer.writerow([
                    "event_id",
                    "instrument_id",
                    "side",
                    "order_type",
                    "price_cents",
                    "quantity",
                ])

                # Same-side orders cannot match, so every slot stays occupied.
                for event_id in range(1, 102):
                    writer.writerow([
                        event_id, 1, "BUY", "LIMIT", 1000, 1
                    ])

            result = self.run_replay(str(path))

            self.assertEqual(result.returncode, 2, result.stderr)
            self.assertEqual(result.stderr, "")

            self.assertIn(
                "Event 101 rejected: order storage is full.",
                result.stdout,
            )
            self.assertIn("Processed events: 101\n", result.stdout)
            self.assertIn("Accepted events: 100\n", result.stdout)
            self.assertIn("Rejected events: 1\n", result.stdout)
            self.assertIn("Recorded trades: 0\n", result.stdout)
            self.assertIn("Trade capacity stops: 0\n", result.stdout)
            self.assertNotIn("Trade: incoming", result.stdout)

    def test_replay_is_repeatable(self):
        first = self.run_replay("tests/input/replay_valid.csv")
        second = self.run_replay("tests/input/replay_valid.csv")

        self.assertEqual(first.returncode, 0, first.stderr)
        self.assertEqual(second.returncode, 0, second.stderr)

        # Separate runs must produce the same events, IDs, trades and totals.
        self.assertEqual(first.stdout, second.stdout)
        self.assertEqual(first.stderr, "")
        self.assertEqual(second.stderr, "")

    def test_python_generated_file_replays(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "generated.csv"
            simulator = PROJECT_ROOT / "simulator" / "market_simulator.py"

            generated = subprocess.run(
                [
                    sys.executable,
                    str(simulator),
                    "--event-count", "20",
                    "--seed", "42",
                    "--output", str(path),
                ],
                cwd=PROJECT_ROOT,
                capture_output=True,
                text=True,
                timeout=10,
            )

            self.assertEqual(
                generated.returncode, 0, generated.stderr
            )
            self.assertTrue(path.exists())

            result = self.run_replay(str(path))

            # Twenty events fit within the current engine capacities.
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stderr, "")
            self.assertIn("Processed events: 20\n", result.stdout)
            self.assertIn("Accepted events: 20\n", result.stdout)
            self.assertIn("Rejected events: 0\n", result.stdout)
            self.assertIn("Trade capacity stops: 0\n", result.stdout)

            # Every generated event must receive an acceptance report.
            self.assertEqual(
                result.stdout.count("accepted | Order ID:"),
                20,
            )

    def test_trade_capacity_returns_exit_code_two(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "trade_capacity.csv"

            with open(
                path, "w", newline="", encoding="utf-8"
            ) as csv_file:
                writer = csv.writer(csv_file)
                writer.writerow([
                    "event_id",
                    "instrument_id",
                    "side",
                    "order_type",
                    "price_cents",
                    "quantity",
                ])

                # Each pair can produce exactly one execution.
                for pair in range(1001):
                    sell_id = pair * 2 + 1
                    buy_id = sell_id + 1

                    writer.writerow([
                        sell_id, 1, "SELL", "LIMIT", 1000, 1
                    ])
                    writer.writerow([
                        buy_id, 1, "BUY", "MARKET", 0, 1
                    ])

            result = self.run_replay(str(path))

            self.assertEqual(result.returncode, 2, result.stderr)
            self.assertEqual(result.stderr, "")
            self.assertIn("Processed events: 2002\n", result.stdout)
            self.assertIn("Accepted events: 2002\n", result.stdout)
            self.assertIn("Rejected events: 0\n", result.stdout)
            self.assertIn("Recorded trades: 1000\n", result.stdout)
            self.assertIn("Trade capacity stops: 1\n", result.stdout)

            self.assertIn(
                "Event 2002 accepted | Order ID: 2002",
                result.stdout,
            )

    def test_replay_keeps_instruments_separate(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "instruments.csv"

            with open(
                path, "w", newline="", encoding="utf-8"
            ) as csv_file:
                writer = csv.writer(csv_file)
                writer.writerow([
                    "event_id",
                    "instrument_id",
                    "side",
                    "order_type",
                    "price_cents",
                    "quantity",
                ])

                writer.writerows([
                    [1, 1, "SELL", "LIMIT", 1000, 2],
                    [2, 2, "BUY", "MARKET", 0, 2],
                    [3, 2, "SELL", "LIMIT", 900, 3],
                    [4, 1, "BUY", "MARKET", 0, 2],
                ])

            result = self.run_replay(str(path))

            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stderr, "")

            # MSFT cannot buy from the existing AAPL sell.
            event_two = next(
                line for line in result.stdout.splitlines()
                if line.startswith("Event 2 accepted")
            )
            self.assertIn("Filled: 0", event_two)
            self.assertIn("cancelled: 2", event_two.lower())

            # AAPL must ignore the cheaper MSFT sell.
            self.assertIn(
                "Trade: incoming ID 4 with existing ID 1"
                " | Price: $10.00 | Quantity: 2",
                result.stdout,
            )
            self.assertEqual(
                result.stdout.count("Trade: incoming"),
                1,
            )

            self.assertIn("Processed events: 4\n", result.stdout)
            self.assertIn("Accepted events: 4\n", result.stdout)
            self.assertIn("Rejected events: 0\n", result.stdout)
            self.assertIn("Recorded trades: 1\n", result.stdout)
            self.assertIn("Trade capacity stops: 0\n", result.stdout)


if __name__ == "__main__":
    unittest.main()