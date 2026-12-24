"""Generate simulated order events for QuantEngine."""
import random
import csv
import argparse
import sys

MAX_INT = 2147483647


def validate_integer(name, value, minimum, maximum):
    """Require a whole number within the inclusive allowed range."""
    if type(value) is not int:
        raise ValueError(f"{name} must be an integer.")

    if value < minimum or value > maximum:
        raise ValueError(
            f"{name} must be between {minimum} and {maximum}."
        )


def validate_config(
    event_count = 100,
    seed = 42,
    min_price = 900,
    max_price = 1100,
    min_quantity = 1,
    max_quantity = 10
):
    """Check all generation settings before creating events."""
    validate_integer("Event count", event_count, 1, 10000)
    validate_integer("Seed", seed, 0, MAX_INT)
    validate_integer("Minimum price", min_price, 1, MAX_INT)
    validate_integer("Maximum price", max_price, 1, MAX_INT)
    validate_integer("Minimum quantity", min_quantity, 1, MAX_INT)
    validate_integer("Maximum quantity", max_quantity, 1, MAX_INT)

    # Each minimum must be no greater than its maximum.
    if min_price > max_price:
        raise ValueError("Minimum price cannot exceed maximum price.")

    if min_quantity > max_quantity:
            raise ValueError("Minimum quantity cannot exceed maximum quantity.")


def generate_events(
    event_count = 100,
    seed = 42,
    min_price = 900,
    max_price = 1100,
    min_quantity = 1,
    max_quantity = 10
):
    """Return a repeatable list of simulated order events."""
    validate_config(
        event_count,
        seed,
        min_price,
        max_price,
        min_quantity,
        max_quantity
    )

    rng = random.Random(seed)
    events = []

    for event_id in range(1, event_count + 1):
        instrument_id = rng.choice((1, 2, 3))
        side = rng.choice(("BUY", "SELL"))

        # random() returns a value from o up to, but exclusing, 1.
        order_type = "LIMIT" if rng.random() < 0.8 else "MARKET"

        if order_type == "LIMIT":
            price_cents = rng.randint(min_price, max_price)
        else:
            price_cents = 0

        quantity = rng.randint(min_quantity, max_quantity)

        # A dictionary stores one event using named fields.
        event = {
            "event_id": event_id,
            "instrument_id": instrument_id,
            "side": side,
            "order_type": order_type,
            "price_cents": price_cents,
            "quantity": quantity
        }

        events.append(event)

    return events


def write_events_csv(events, output_path):
    """Write generated events to a new CSV file without overwriting."""
    fieldnames = [
        "event_id",
        "instrument_id",
        "side",
        "order_type",
        "price_cents",
        "quantity",
    ]

    # "x" creates a new file and rejects an existing path.
    # newline="" lets the csv module handle line endings correctly.
    with open(output_path, "x", newline="", encoding="utf-8") as csv_file:
        writer = csv.DictWriter(csv_file, fieldnames=fieldnames)
        writer.writeheader()
        writer.writerows(events)  


def build_argument_parser():
    """Define the simulator's command-line options."""
    parser = argparse.ArgumentParser(
        description = "Generate repeatable simulated orders for QuantEngine."
    )

    parser.add_argument(
        "--event-count",
        type = int,
        default = 100,
        help = "Number of events, from 1 to 10000 (default: 100)."
    )

    parser.add_argument(
            "--seed",
            type = int,
            default = 42,
            help = "Random seed, from 0 to 2147483647 (default: 42)."
    )

    parser.add_argument(
            "--min-price",
            type = int,
            default = 900,
            help = "Minimum limit price in cents (default: 900)."
    )

    parser.add_argument(
            "--max-price",
            type = int,
            default = 1100,
            help = "Maximum limit price in cents (default: 1100)."
    )

    parser.add_argument(
            "--min-quantity",
            type = int,
            default = 1,
            help = "Minimum quantity (default: 1)."
    )

    parser.add_argument(
            "--max-quantity",
            type = int,
            default = 10,
            help = "Maximum quantity (default: 10)."
    )

    parser.add_argument(
        "--output",
        required = True,
        help = "New output CSV path; existing file are not overwritten."
    )

    return parser


def main():
    """Read options, generate events and export them."""
    parser = build_argument_parser()
    args = parser.parse_args()

    try:
        # Generation validates every setting before any file is opened.
        events = generate_events(
            event_count = args.event_count,
            seed = args.seed,
            min_price = args.min_price,
            max_price = args.max_price,
            min_quantity = args.min_quantity,
            max_quantity = args.max_quantity,
        )

        write_events_csv(events, args.output)

    except ValueError as error:
        print(f"Invalid configuration: {error}", file = sys.stderr)
        return 1

    except FileExistsError:
        print(
            f"Output already exists: {args.output}. Choose a new path.",
            file = sys.stderr
        )
        return 1

    except OSError as error:
        print(f"Could not write output: {error}", file = sys.stderr)
        return 1

    print(f"Wrote {len(events)} events to {args.output}")
    return 0

if __name__ == "__main__":
    sys.exit(main())