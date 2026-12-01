use cxx_qt_build::{CxxQtBuilder, QmlModule};

fn main() {
    CxxQtBuilder::new_qml_module(QmlModule::new("org.elysium.launcher").qml_file("qml/Main.qml"))
        .files(["src/controller.rs"])
        .build();
}
