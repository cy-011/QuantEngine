import unittest
import random
import csv
import tempfile
from pathlib import Path
import subprocess
import sys

from simulator.market_simulator import (
    MAX_INT,
    generate_events,
    validate_config,
    write_events_csv
)


class TestConfiguration(unittest.TestCase):
    def test_default_configuration(self):
        # validate settings should finish without raising an error.
        validate_config()

    def test_valid_boundaries(self):
        # Equal minimum and maximum values are allowed.
        validate_config(
            event_count = 1,
            seed = 0,
            min_price = 1,
            max_price = 1,
            min_quantity = 1,
            max_quantity = 1
        )

        validate_config(
            event_count = 10000,
            seed = MAX_INT,
            min_price = MAX_INT,
            max_price = MAX_INT,
            min_quantity = MAX_INT,
            max_quantity = MAX_INT,
        )

    def test_invalid_event_count(self):
        # Each call must raise ValueError.
        for count in (0, -1, 10001, 2.5, "100", True):
            with self.subTest(event_count = count):
                with self.assertRaises(ValueError):
                    validate_config(event_count = count)

    def test_invalid_seed(self):
        for seed in (-1, MAX_INT + 1, 1.5, "42", True):
            with self.subTest(seed = seed):
                with self.assertRaises(ValueError):
                    validate_config(seed = seed)

    def test_reversed_ranges(self):
        with self.assertRaises(ValueError):
            validate_config(min_price = 1100, max_price = 900)

        with self.assertRaises(ValueError):
            validate_config(min_quantity = 10, max_quantity = 1)

    def test_invalid_price_and_quantity(self):
        with self.assertRaises(ValueError):
            validate_config(min_price = 0)

        with self.assertRaises(ValueError):
            validate_config(max_price = MAX_INT + 1)

        with self.assertRaises(ValueError):
            validate_config(min_quantity = -1)

        with self.assertRaises(ValueError):
            validate_config(max_quantity = 2.5)


class TestEventGeneration(unittest.TestCase):
    def test_event_count_and_ids(self):
        events = generate_events(event_count = 20)

        self.assertEqual(len(events), 20)

        for expected_id, event in enumerate(events, start = 1):
            self.assertEqual(event["event_id"], expected_id)

    def test_event_values(self):
        events = generate_events(event_count=100)

        for event in events:
            with self.subTest(event_id = event["event_id"]):
                self.assertIn(event["instrument_id"], (1, 2, 3))
                self.assertIn(event["side"], ("BUY", "SELL"))
                self.assertIn(event["order_type"], ("LIMIT", "MARKET"))

                self.assertGreaterEqual(event["quantity"], 1)
                self.assertLessEqual(event["quantity"], 10)

                if event["order_type"] == "LIMIT":
                    self.assertGreaterEqual(event["price_cents"], 900)
                    self.assertLessEqual(event["price_cents"], 1100)
                else:
                    self.assertEqual(event["price_cents"], 0)

    def test_same_seed_repeats_events(self):
        first = generate_events(event_count = 30, seed = 42)
        second = generate_events(event_count = 30, seed = 42)

        self.assertEqual(first, second)

    def test_fixed_price_and_quantity(self):
        events = generate_events(
            event_count = 20,
            min_price = 1000,
            max_price = 1000,
            min_quantity = 3,
            max_quantity = 3,
        )

        for event in events:
            self.assertEqual(event["quantity"], 3)

            if event["order_type"] == "LIMIT":
                self.assertEqual(event["price_cents"], 1000)
            else:
                self.assertEqual(event["price_cents"], 0)

    def test_invalid_configuration_is_rejected(self):
        with self.assertRaises(ValueError):
            generate_events(event_count=0)

    def test_global_random_state_is_preserved(self):
        # Capture the global generator's state before generation.
        original_state = random.getstate()

        generate_events(event_count=20, seed=42)

        # Our dedicated generator must leave global state unchanged.
        self.assertEqual(random.getstate(), original_state)


class TestCsvExport(unittest.TestCase):
    def test_csv_contents(self):
        events = generate_events(event_count = 5)

        # TempporaryDirectory creates a folder and cleans it up afterwards.
        with tempfile.TemporaryDirectory() as directory:
            output_path = Path(directory) / "events.csv"

            write_events_csv(events, output_path)

            with open(
                output_path, "r", newline="", encoding="utf-8"
            ) as csv_file:
                reader = csv.DictReader(csv_file)

                self.assertEqual(
                    reader.fieldnames,
                    [
                        "event_id",
                        "instrument_id",
                        "side",
                        "order_type",
                        "price_cents",
                        "quantity"
                    ]
                )

                rows = list(reader)

            # CSV values are read as strings.
            expected_rows = [
                {key: str(value) for key, value in event.items()}
                for event in events
            ]

            self.assertEqual(rows, expected_rows)

    def test_existing_file_is_preserved(self):
        with tempfile.TemporaryDirectory() as directory:
            output_path = Path(directory) / "events.csv"
            output_path.write_text("Keep this content.\n", encoding="utf-8")

            events = generate_events(event_count = 5)

            # Exclusive creation must reject an existing file.
            with self.assertRaises(FileExistsError):
                write_events_csv(events, output_path)

            self.assertEqual(
                output_path.read_text(encoding="utf-8"),
                "Keep this content.\n"
            )


class TestCommandLine(unittest.TestCase):
    def run_simulator(self, *arguments):
        # Use the same Python interpreter that is running these tests.
        script = (
            Path(__file__).resolve().parents[1]
            / "simulator"
            / "market_simulator.py"
        )

        return subprocess.run(
            [sys.executable, str(script), *arguments],
            capture_output=True,
            text=True,
        )

    def test_cli_creates_csv(self):
        with tempfile.TemporaryDirectory() as directory:
            output_path = Path(directory) / "events.csv"

            result = self.run_simulator(
                "--event-count", "5",
                "--seed", "42",
                "--output", str(output_path),
            )

            self.assertEqual(result.returncode, 0, result.stderr)

            with open(
                output_path, "r", newline="", encoding="utf-8"
            ) as csv_file:
                rows = list(csv.DictReader(csv_file))

            self.assertEqual(len(rows), 5)
            self.assertIn("Wrote 5 events", result.stdout)

    def test_cli_rejects_invalid_configuration(self):
        with tempfile.TemporaryDirectory() as directory:
            output_path = Path(directory) / "invalid.csv"

            result = self.run_simulator(
                "--event-count", "0",
                "--output", str(output_path),
            )

            self.assertEqual(result.returncode, 1)
            self.assertIn("Invalid configuration:", result.stderr)
            self.assertFalse(output_path.exists())

    def test_cli_preserves_existing_file(self):
        with tempfile.TemporaryDirectory() as directory:
            output_path = Path(directory) / "existing.csv"
            output_path.write_text("Keep this.\n", encoding="utf-8")

            result = self.run_simulator(
                "--output", str(output_path),
            )

            self.assertEqual(result.returncode, 1)
            self.assertIn("Output already exists:", result.stderr)
            self.assertEqual(
                output_path.read_text(encoding="utf-8"),
                "Keep this.\n",
            )

    def test_cli_requires_output(self):
        result = self.run_simulator("--event-count", "5")

        self.assertEqual(result.returncode, 2)
        self.assertIn("--output", result.stderr)


if __name__ == "__main__":
    unittest.main()