from __future__ import annotations

import argparse
from pathlib import Path

import matplotlib.pyplot as plt
import pandas as pd


REQUIRED_COLUMNS = {
    "cities": {"city", "x", "y"},
    "distances": {"city_a", "city_b", "distance"},
    "routes": {"order", "city"},
}


def read_csv(path: Path, columns: set[str]) -> pd.DataFrame:
    if not path.is_file():
        raise FileNotFoundError(f"CSV file not found: {path}")
    data = pd.read_csv(path)
    missing = columns - set(data.columns)
    if missing:
        raise ValueError(f"{path} is missing columns: {', '.join(sorted(missing))}")
    return data


def plot_route(
    cities: pd.DataFrame,
    distances: pd.DataFrame,
    route: pd.DataFrame,
    title: str,
    output_path: Path,
    show_all_distances: bool,
    axis_unit: str,
) -> None:
    route_cities = (
        route.sort_values("order")
        .merge(cities, on="city", how="left", validate="many_to_one")
    )
    if route_cities.empty:
        raise ValueError("Route CSV is empty")
    if route_cities[["x", "y"]].isna().any().any():
        raise ValueError("A route references an unknown city")

    figure, axis = plt.subplots(figsize=(12, 9))
    if show_all_distances:
        for edge in distances.itertuples(index=False):
            city_a = cities.loc[cities["city"] == edge.city_a]
            city_b = cities.loc[cities["city"] == edge.city_b]
            if city_a.empty or city_b.empty:
                raise ValueError("distances.csv references an unknown city")
            point_a = city_a.iloc[0]
            point_b = city_b.iloc[0]
            axis.plot(
                [point_a.x, point_b.x],
                [point_a.y, point_b.y],
                color="gray",
                alpha=0.35,
                linewidth=1,
                zorder=1,
            )

    closed_route = pd.concat(
        [route_cities, route_cities.iloc[[0]]],
        ignore_index=True,
    )
    axis.plot(
        closed_route["x"],
        closed_route["y"],
        color="red",
        linewidth=2.8,
        marker="o",
        markersize=5,
        label="Optimal route",
        zorder=2,
    )
    for start, end in zip(
        closed_route.iloc[:-1].itertuples(),
        closed_route.iloc[1:].itertuples(),
    ):
        axis.annotate(
            "",
            xy=(end.x, end.y),
            xytext=(start.x, start.y),
            arrowprops={
                "arrowstyle": "->",
                "color": "red",
                "linewidth": 1.5,
                "shrinkA": 10,
                "shrinkB": 10,
            },
            zorder=5,
        )

    axis.scatter(
        cities["x"], cities["y"], s=100, color="royalblue",
        edgecolors="black", zorder=3,
    )
    initial_city = cities.loc[cities["city"] == route_cities.iloc[0]["city"]]
    axis.scatter(
        initial_city["x"], initial_city["y"], s=100, color="orange",
        edgecolors="black", label="Initial city", zorder=4,
    )
    for city in cities.itertuples(index=False):
        axis.annotate(
            f"City {int(city.city)}", (city.x, city.y),
            xytext=(7, 7), textcoords="offset points", fontsize=9,
        )

    unit_label = f" ({axis_unit})" if axis_unit else ""
    axis.set_title(title)
    axis.set_xlabel(f"X{unit_label}")
    axis.set_ylabel(f"Y{unit_label}")
    axis.grid(True, alpha=0.3)
    axis.legend()
    axis.axis("equal")
    figure.tight_layout()
    figure.savefig(output_path, dpi=200)
    plt.close(figure)


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate TSP route plots.")
    parser.add_argument(
        "--output-dir",
        type=Path,
        default=Path(__file__).resolve().parent.parent / "output",
    )
    parser.add_argument(
        "--route-only",
        action="store_true",
        help="Hide all non-route distance edges.",
    )
    parser.add_argument(
        "--axis-unit",
        default="",
        help="Unit shown on the coordinate axes, such as km.",
    )
    args = parser.parse_args()
    output_dir = args.output_dir
    cities = read_csv(output_dir / "cities.csv", REQUIRED_COLUMNS["cities"])
    distances = read_csv(
        output_dir / "distances.csv", REQUIRED_COLUMNS["distances"]
    )

    for route_name in ("sequential", "parallel"):
        route = read_csv(
            output_dir / f"{route_name}_route.csv",
            REQUIRED_COLUMNS["routes"],
        )
        plot_route(
            cities,
            distances,
            route,
            f"Traveling Salesman Problem (N={len(cities)})",
            output_dir / f"{route_name}_route.png",
            not args.route_only,
            args.axis_unit,
        )


if __name__ == "__main__":
    main()
