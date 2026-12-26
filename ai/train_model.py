import os
import pandas as pd
from sklearn.linear_model import LogisticRegression
from sklearn.model_selection import train_test_split
from sklearn.metrics import accuracy_score


def train_and_export(features_csv="data/training/features.csv", header_out="ai/model_weights.h"):
    # resolving paths relative to project root for reliable execution
    base_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    if not os.path.isabs(features_csv):
        features_csv = os.path.join(base_dir, features_csv)
    if not os.path.isabs(header_out):
        header_out = os.path.join(base_dir, header_out)

    # loading prepared training features and fitting multinomial logistic regression
    df = pd.read_csv(features_csv)
    feature_cols = [
        "pac_x_norm", "pac_y_norm", "prev_dx", "prev_dy",
        "open_up", "open_right", "open_down", "open_left",
    ]
    x_data = df[feature_cols].values
    y_data = df["label"].values

    x_train, x_test, y_train, y_test = train_test_split(x_data, y_data, test_size=0.2, random_state=42)
    model = LogisticRegression(max_iter=500)
    model.fit(x_train, y_train)

    preds = model.predict(x_test)
    acc = accuracy_score(y_test, preds)
    print(f"validation accuracy: {acc * 100.0:.2f}%")

    # exporting learned weights and biases to c header for zero-dependency inference
    os.makedirs(os.path.dirname(header_out), exist_ok=True)
    with open(header_out, "w") as fp:
        fp.write("#ifndef MODEL_WEIGHTS_H\n#define MODEL_WEIGHTS_H\n\n")
        fp.write("#define AI_NUM_FEATURES 8\n#define AI_NUM_CLASSES 4\n\n")
        fp.write("static const double AI_MODEL_WEIGHTS[AI_NUM_CLASSES][AI_NUM_FEATURES] = {\n")
        for idx, row in enumerate(model.coef_):
            vals = ", ".join(f"{v:.6f}" for v in row)
            comma = "," if idx < len(model.coef_) - 1 else ""
            fp.write(f"    {{{vals}}}{comma}\n")
        fp.write("};\n\n")
        bias_vals = ", ".join(f"{b:.6f}" for b in model.intercept_)
        fp.write(f"static const double AI_MODEL_BIAS[AI_NUM_CLASSES] = {{{bias_vals}}};\n\n")
        fp.write("#endif\n")

    print(f"exported c model weights to {header_out}")


if __name__ == "__main__":
    train_and_export()
