import sys
from pathlib import Path

import yaml
from PySide6.QtCore import QByteArray, Qt
from PySide6.QtWidgets import QApplication, QDockWidget, QMainWindow, QWidget


def generate_view(source: Path, destination: Path) -> None:
    config = yaml.safe_load(source.read_text(encoding="utf-8"))
    geometry = config["Window Geometry"]

    app = QApplication(["numeric-pose-layout", "-platform", "offscreen"])
    window = QMainWindow()
    window.setCentralWidget(QWidget())
    window.addToolBar("Tools").setObjectName("Tools")

    # Use the dock names from the bundled RViz view when restoring its Qt layout.
    docks = {}
    for panel in config["Panels"]:
        name = panel["Name"]
        dock = QDockWidget(name, window)
        dock.setObjectName(name)
        dock.setWidget(QWidget(dock))
        window.addDockWidget(Qt.DockWidgetArea.LeftDockWidgetArea, dock)
        docks[name] = dock

    original_state = QByteArray.fromHex(geometry["QMainWindow State"].encode("ascii"))
    if not window.restoreState(original_state):
        raise RuntimeError("Could not restore the default Nav2 dock layout")

    last_dock = docks["Displays"]
    for panel_type, name in (("InitialPose", "数字定位"), ("LivePose", "实时定位")):
        dock = QDockWidget(name, window)
        dock.setObjectName(name)
        dock.setWidget(QWidget(dock))
        window.tabifyDockWidget(last_dock, dock)
        last_dock = dock
        config["Panels"].append({"Class": f"shao_bing_rviz_pose/{panel_type}", "Name": name})
        geometry[name] = {"collapsed": False}

    window.resize(1500, 900)
    window.show()
    last_dock.raise_()
    app.processEvents()

    config["Visualization Manager"]["Displays"].append({
        "Class": "rviz_default_plugins/Pose",
        "Name": "3D 位姿预览",
        "Enabled": True,
        "Value": True,
        "Shape": "Axes",
        "Axes Length": 0.35,
        "Axes Radius": 0.025,
        "Topic": {
            "Value": "numeric_pose_preview",
            "Depth": 1,
            "History Policy": "Keep Last",
            "Reliability Policy": "Reliable",
            "Durability Policy": "Transient Local",
        },
    })
    camera = config["Visualization Manager"]["Views"]["Current"]
    camera.update(X=0.0, Y=0.0)
    geometry["QMainWindow State"] = bytes(window.saveState().toHex()).decode("ascii")
    geometry.update(X=70, Y=55, Width=1500, Height=900)
    destination.write_text(
        yaml.safe_dump(config, allow_unicode=True, sort_keys=False),
        encoding="utf-8",
    )


if __name__ == "__main__":
    generate_view(Path(sys.argv[1]), Path(sys.argv[2]))
