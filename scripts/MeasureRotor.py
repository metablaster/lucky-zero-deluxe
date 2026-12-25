#!/usr/bin/env python3

#
# Report angular centers of green pockets in a roulette rotor image.
# Finds green pixels and calculates their centroid, combining green regions at similar angles.
# It doesn't detect or center the 0/00 labels since numbers may not be perfectly centered.
#

import argparse
import math

from collections import deque
from pathlib import Path
from PIL import Image

def green_pocket_angles(image_path: Path) -> list[float]:
    image = Image.open(image_path).convert("RGB")
    width, height = image.size
    center_x = (width - 1) / 2
    center_y = (height - 1) / 2
    min_radius = min(width, height) * 0.25
    pixels = image.load()

    remaining = {
        (x, y)
        for y in range(height)
        for x in range(width)
        if (
            math.hypot(x - center_x, y - center_y) > min_radius
            and (green := pixels[x, y][1]) > 65
            and green > pixels[x, y][0] * 1.5
            and green > pixels[x, y][2] * 1.15
        )
    }

    components = []
    while remaining:
        start = remaining.pop()
        queue = deque([start])
        count = sum_x = sum_y = 0

        while queue:
            x, y = queue.popleft()
            count += 1
            sum_x += x
            sum_y += y
            for neighbor in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)):
                if neighbor in remaining:
                    remaining.remove(neighbor)
                    queue.append(neighbor)

        if count >= 8:
            angle = math.degrees(
                math.atan2(sum_y / count - center_y, sum_x / count - center_x)
            ) % 360
            components.append((angle, count))

    clusters: list[list[tuple[float, int]]] = []
    for angle, count in sorted(components):
        for cluster in clusters:
            reference = cluster_angle(cluster)
            difference = abs((angle - reference + 180) % 360 - 180)
            if difference <= 4:
                cluster.append((angle, count))
                break
        else:
            clusters.append([(angle, count)])

    return sorted(cluster_angle(cluster) for cluster in clusters)


def cluster_angle(cluster: list[tuple[float, int]]) -> float:
    x = sum(math.cos(math.radians(angle)) * count for angle, count in cluster)
    y = sum(math.sin(math.radians(angle)) * count for angle, count in cluster)
    return math.degrees(math.atan2(y, x)) % 360


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "image",
        type=Path,
        help="path to the rotor image to measure",
    )
    args = parser.parse_args()

    angles = green_pocket_angles(args.image)
    if not angles:
        parser.error(f"no green pocket components found in {args.image}")
    print(
        "Green pocket centers, clockwise from +x: "
        + ", ".join(f"{angle:.1f}°" for angle in angles)
    )


if __name__ == "__main__":
    main()
