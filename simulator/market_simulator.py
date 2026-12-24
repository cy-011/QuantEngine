"""Generate simulated order events for QuantEngine."""
import random
import csv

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

if __name__ == "__main__":
    # Temporary export check before adding command-line options.
    events = generate_events(event_count=5)
    write_events_csv(events, "sample_events.csv")
    print(f"Wrote {len(events)} events to sample_events.csv")