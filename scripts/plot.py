from __future__ import annotations

import argparse
from pathlib import Path

from adjustText import adjust_text
from matplotlib.collections import LineCollection
import matplotlib.pyplot as plt
import pandas as pd
import seaborn as sns


REQUIRED_COLUMNS = {
    "cities": {"city", "x", "y"},
    "distances": {"city_a", "city_b", "distance"},
    "routes": {"order", "city"},
}

PALETTE = {
    "route": "#D55E00",        
    "node": "#0072B2",        
    "start_node": "#E69F00",   
    "bg_edge": "#B8B8B8",
}


def configure_style() -> None:
    sns.set_theme(context="talk", style="ticks", palette="colorblind")
    plt.rcParams.update(
        {
            "axes.titlesize": 15,
            "axes.titleweight": "bold",
            "axes.labelsize": 12,
            "legend.fontsize": 11,
            "xtick.labelsize": 10,
            "ytick.labelsize": 10,
        }
    )


def read_csv(path: Path, columns: set[str]) -> pd.DataFrame:
    if not path.is_file():
        raise FileNotFoundError(f"CSV file not found: {path}")
    data = pd.read_csv(path)
    missing = columns - set(data.columns)
    if missing:
        raise ValueError(f"{path} is missing columns: {', '.join(sorted(missing))}")
    return data


def build_edge_lookup(
    valid_cities: set[int], distances: pd.DataFrame
) -> dict[tuple[int, int], float]:
    cities_a: list[int] = [int(v) for v in distances["city_a"].tolist()]
    cities_b: list[int] = [int(v) for v in distances["city_b"].tolist()]
    edge_dists: list[float] = [float(v) for v in distances["distance"].tolist()]

    if not (set(cities_a) | set(cities_b)).issubset(valid_cities):
        raise ValueError("distances.csv references an unknown city")

    return {
        (a, b): dist
        for a, b, dist in zip(cities_a, cities_b, edge_dists)
    }


def plot_route(
    cities: pd.DataFrame,
    distances: pd.DataFrame,
    route: pd.DataFrame,
    title: str,
    output_path: Path,
    show_all_distances: bool,
    show_edge_weights: bool,
    axis_unit: str,
    export_vector: bool,
) -> None:
    route_cities = (
        route.sort_values("order")
        .merge(cities, on="city", how="left", validate="many_to_one")
    )
    if route_cities.empty:
        raise ValueError("Route CSV is empty")
    if route_cities[["x", "y"]].isna().any().any():
        raise ValueError("A route references an unknown city")

    city_ids: list[int] = [int(v) for v in cities["city"].tolist()]
    city_xs: list[float] = [float(v) for v in cities["x"].tolist()]
    city_ys: list[float] = [float(v) for v in cities["y"].tolist()]
    coord_map: dict[int, tuple[float, float]] = dict(
        zip(city_ids, zip(city_xs, city_ys))
    )

    edge_lookup = build_edge_lookup(set(city_ids), distances)
    figure, axis = plt.subplots(figsize=(12.8, 7.2))

    if show_all_distances:
        unique_pairs = {
            (min(u, v), max(u, v))
            for (u, v) in edge_lookup
            if u != v
        }
        segments = [
            [coord_map[u], coord_map[v]]
            for (u, v) in sorted(unique_pairs)
        ]
        collection = LineCollection(
            segments,
            colors=PALETTE["bg_edge"],
            linewidths=0.9,
            alpha=0.35,
            zorder=1,
        )
        axis.add_collection(collection)

    ordered_cities: list[int] = [int(v) for v in route_cities["city"].tolist()]
    ordered_x: list[float] = [float(v) for v in route_cities["x"].tolist()]
    ordered_y: list[float] = [float(v) for v in route_cities["y"].tolist()]

    closed_cities = ordered_cities + [ordered_cities[0]]
    closed_x = ordered_x + [ordered_x[0]]
    closed_y = ordered_y + [ordered_y[0]]

    axis.plot(
        closed_x,
        closed_y,
        color=PALETTE["route"],
        linewidth=2.8,
        label="Rota ótima",
        zorder=2,
    )

    total_cost = 0.0
    weight_labels = []
    for idx in range(len(ordered_cities)):
        u, v = closed_cities[idx], closed_cities[idx + 1]
        x1, y1 = closed_x[idx], closed_y[idx]
        x2, y2 = closed_x[idx + 1], closed_y[idx + 1]

        dist = edge_lookup.get((u, v), edge_lookup.get((v, u)))
        if dist is None:
            raise ValueError(f"Missing distance between cities {u} and {v}")
        total_cost += dist

        axis.annotate(
            "",
            xy=(x2, y2),
            xytext=(x1, y1),
            arrowprops={
                "arrowstyle": "-|>",
                "color": PALETTE["route"],
                "linewidth": 1.6,
                "mutation_scale": 13,
                "shrinkA": 12,
                "shrinkB": 12,
            },
            zorder=4,
        )

        if show_edge_weights:
            mid_x: float = (x1 + x2) * 0.5
            mid_y: float = (y1 + y2) * 0.5
            label = axis.text(
                mid_x,
                mid_y,
                f"{dist:.1f}",
                fontsize=8.5,
                color="#222222",
                ha="center",
                va="center",
                bbox={
                    "boxstyle": "round,pad=0.18",
                    "facecolor": "white",
                    "edgecolor": "#DDDDDD",
                    "linewidth": 0.6,
                    "alpha": 0.88,
                },
                zorder=5,
            )
            weight_labels.append(label)

    start_city_id = ordered_cities[0]
    other_cities = cities[cities["city"] != start_city_id]
    initial_city = cities[cities["city"] == start_city_id]

    axis.scatter(
        other_cities["x"],
        other_cities["y"],
        s=320,
        color=PALETTE["node"],
        edgecolors="white",
        linewidths=1.5,
        label="Cidades",
        zorder=6,
    )
    axis.scatter(
        initial_city["x"],
        initial_city["y"],
        s=380,
        color=PALETTE["start_node"],
        edgecolors="#111111",
        linewidths=1.5,
        label=f"Origem (Cidade {start_city_id})",
        zorder=7,
    )

    for cid, (cx, cy) in coord_map.items():
        is_start = cid == start_city_id
        axis.text(
            cx,
            cy,
            str(cid),
            color="#111111" if is_start else "white",
            fontsize=9.5,
            fontweight="bold",
            ha="center",
            va="center",
            zorder=8,
        )

    if weight_labels:
        adjust_text(
            weight_labels,
            x=city_xs,
            y=city_ys,
            ax=axis,
        )

    unit_suffix = f" {axis_unit}" if axis_unit else ""
    axis_unit_label = f" ({axis_unit})" if axis_unit else ""
    axis.set_title(
        f"{title} — Custo total: {total_cost:.2f}{unit_suffix}",
        pad=14,
    )
    axis.set_xlabel(f"Coordenada X{axis_unit_label}")
    axis.set_ylabel(f"Coordenada Y{axis_unit_label}")
    axis.grid(True, linestyle="--", linewidth=0.6, alpha=0.35)
    axis.set_aspect("equal", adjustable="datalim")
    axis.legend(frameon=False, loc="best")
    sns.despine(ax=axis)

    figure.tight_layout()
    figure.savefig(output_path, dpi=300)
    if export_vector:
        figure.savefig(output_path.with_suffix(".pdf"))
    plt.close(figure)


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate TSP route plots for slides.")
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
        "--hide-weights",
        action="store_true",
        help="Hide distance labels along optimal route edges.",
    )
    parser.add_argument(
        "--axis-unit",
        default="",
        help="Unit shown on the coordinate axes, such as km.",
    )
    parser.add_argument(
        "--no-pdf",
        action="store_true",
        help="Skip vector PDF export and save only 300 DPI PNG files.",
    )
    args = parser.parse_args()

    configure_style()
    output_dir = args.output_dir
    cities = read_csv(output_dir / "cities.csv", REQUIRED_COLUMNS["cities"])
    distances = read_csv(
        output_dir / "distances.csv", REQUIRED_COLUMNS["distances"]
    )

    labels = {
        "sequential": "Busca Sequencial",
        "parallel": "Busca Paralela",
    }
    show_weights = not args.hide_weights and len(cities) <= 15

    for route_name, label in labels.items():
        route = read_csv(
            output_dir / f"{route_name}_route.csv",
            REQUIRED_COLUMNS["routes"],
        )
        plot_route(
            cities=cities,
            distances=distances,
            route=route,
            title=f"TSP ({label}, N = {len(cities)})",
            output_path=output_dir / f"{route_name}_route.png",
            show_all_distances=not args.route_only,
            show_edge_weights=show_weights,
            axis_unit=args.axis_unit,
            export_vector=not args.no_pdf,
        )


if __name__ == "__main__":
    main()